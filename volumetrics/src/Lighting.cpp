#include "volumetrics/Lighting.h"

#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <glm/gtc/constants.hpp>

#if defined(_OPENMP)
#include <omp.h>
#endif

// The AVX2 path processes eight neighbouring pixels at once. It is compiled on
// 64-bit x86 only and selected at run time, so the DLL still starts on CPUs
// without AVX2. FMA is deliberately NOT used: separate multiply and add keep
// every rounding step identical to the scalar code (bit-identical output).
#if (defined(_M_X64) || defined(__x86_64__)) && (defined(_MSC_VER) || defined(__GNUC__) || defined(__clang__))
#define VOLUMETRICS_AVX2 1
#include <immintrin.h>
#if defined(_MSC_VER)
#include <intrin.h>
#define VOLUMETRICS_AVX2_TARGET
#else
#define VOLUMETRICS_AVX2_TARGET __attribute__((target("avx2")))
#endif
#else
#define VOLUMETRICS_AVX2 0
#endif

namespace
{
    enum class ShadowMode { None, Affine, General };

    struct Cascade
    {
        // xyz columns retain GLM's original pairwise multiplication order.
        std::array<glm::vec3, 4> columns;
        const glm::mat4* matrix = nullptr;
        const float* depth = nullptr;
    };

    struct Shadows
    {
        std::array<Cascade, 4> cascades;
        std::array<float, 4> splits;
        glm::vec4 viewZ;
        int width, maxX, maxY;
        float textureWidth, textureHeight, bias;
    };

    // Values that are identical for every pixel of one integration.
    // Computed once and only read inside the (possibly parallel) row loop.
    struct RayConstants
    {
        float density;
        float albedo;
        float gSquared;
        float twiceG;
        int steps;
        float maxDistance;
        bool directional;
        glm::vec3 lightDirection;
        glm::vec3 ambientRadiance;
    };

    // Per-pixel ray setup, shared by the scalar and the AVX2 code so that the
    // setup math exists exactly once.
    struct RayPrep
    {
        bool valid = false;
        float totalT = 1.0f;
        float stepLength = 0.0f;
        float stepT = 1.0f;
        glm::vec3 ray{0.0f};
        glm::vec3 source{0.0f};
    };

    Shadows PrepareShadows(const VolumetricFrame& frame, float bias,
                           std::span<const float> depth)
    {
        Shadows result;
        result.splits = frame.shadowSplits;
        result.viewZ = {frame.view[0][2], frame.view[1][2], frame.view[2][2], frame.view[3][2]};
        result.width = frame.shadowWidth;
        result.maxX = frame.shadowWidth - 1;
        result.maxY = frame.shadowHeight - 1;
        result.textureWidth = static_cast<float>(frame.shadowWidth);
        result.textureHeight = static_cast<float>(frame.shadowHeight);
        result.bias = bias;
        const size_t layerSize = size_t(frame.shadowWidth) * frame.shadowHeight;
        for (size_t i = 0; i < result.cascades.size(); ++i)
        {
            auto& cascade = result.cascades[i];
            cascade.matrix = &frame.shadowMatrices[i];
            for (size_t column = 0; column < 4; ++column)
            {
                cascade.columns[column] = glm::vec3(frame.shadowMatrices[i][column]);
            }
            cascade.depth = depth.data() + i * layerSize;
        }
        return result;
    }

    bool HasAffineOrderedShadows(const VolumetricFrame& frame)
    {
        if (!std::is_sorted(frame.shadowSplits.begin(), frame.shadowSplits.end()))
        {
            return false;
        }
        for (const auto& matrix : frame.shadowMatrices)
        {
            if (matrix[0][3] != 0.0f || matrix[1][3] != 0.0f ||
                matrix[2][3] != 0.0f || matrix[3][3] != 1.0f)
            {
                return false;
            }
        }
        return true;
    }

    RayConstants PrepareRayConstants(const VolumetricFrame& frame, const VolumetricSettings& settings)
    {
        RayConstants constants;
        constants.density = std::max(settings.density, 0.0f);
        constants.albedo = std::clamp(settings.scatteringAlbedo, 0.0f, 1.0f);
        const float g = std::clamp(settings.anisotropy, -0.9f, 0.9f);
        constants.gSquared = g * g;
        constants.twiceG = 2.0f * g;
        constants.steps = std::clamp(settings.steps, 1, 256);
        constants.maxDistance = std::max(settings.maxDistance, 0.0f);
        constants.directional = constants.albedo != 0.0f && frame.lightRadiance != glm::vec3(0.0f);
        constants.lightDirection = constants.directional
            ? glm::normalize(frame.lightDirection)
            : glm::vec3(0.0f);
        constants.ambientRadiance = glm::max(settings.fogColor, glm::vec3(0.0f))
                                  * std::max(settings.ambientIntensity, 0.0f);
        return constants;
    }

    template<ShadowMode mode>
    #if defined(_MSC_VER)
    __forceinline
    #endif
    float Visibility(const Shadows& shadows, const glm::vec3& position, int& cascade)
    {
        const auto& row = shadows.viewZ;
        const float viewDepth = -((row.x * position.x + row.y * position.y)
                               + (row.z * position.z + row.w));
        if constexpr (mode == ShadowMode::Affine)
        {
            // Reuse the previous cascade along this ray. Both directions are
            // supported, including a return from beyond the last cascade.
            while (cascade > 0 && viewDepth <= shadows.splits[cascade - 1])
            {
                --cascade;
            }
        }
        else
        {
            // General path also preserves unsorted-split behavior.
            cascade = 0;
        }
        while (cascade < 4 && viewDepth > shadows.splits[cascade])
        {
            ++cascade;
        }
        if (cascade == 4)
        {
            return 1.0f;
        }

        const auto& layer = shadows.cascades[cascade];
        glm::vec3 uvz;
        if constexpr (mode == ShadowMode::Affine)
        {
            // Directional CSM matrices have exactly w=1: no w calculation,
            // near-zero check or perspective division is needed. Do not
            // reassociate into origin+t*direction: texel-edge rounding matters.
            const auto& c = layer.columns;
            const glm::vec3 clip = (c[0] * position.x + c[1] * position.y)
                                 + (c[2] * position.z + c[3]);
            uvz = clip * 0.5f + 0.5f;
        }
        else
        {
            const glm::vec4 clip = *layer.matrix * glm::vec4(position, 1.0f);
            if (std::abs(clip.w) < 1e-8f)
            {
                return 1.0f;
            }
            uvz = glm::vec3(clip) / clip.w * 0.5f + 0.5f;
        }
        if (uvz.x < 0.0f || uvz.x >= 1.0f || uvz.y < 0.0f || uvz.y >= 1.0f ||
            uvz.z < 0.0f || uvz.z > 1.0f)
        {
            return 1.0f;
        }
        const int x = std::min(int(uvz.x * shadows.textureWidth), shadows.maxX);
        const int y = std::min(int(uvz.y * shadows.textureHeight), shadows.maxY);
        const size_t index = size_t(y) * shadows.width + x;
        return uvz.z - shadows.bias <= layer.depth[index] ? 1.0f : 0.0f;
    }

    // Ray setup for one pixel: unprojection, distance, transmittance and, when a
    // directional light contributes, the per-step source term.
    RayPrep PrepareRay(const VolumetricFrame& frame, const RayConstants& constants,
                       int width, int x, float v, float sceneDepthValue)
    {
        RayPrep prep;
        const glm::vec2 uv((float(x) + 0.5f) / width, v);
        const glm::vec4 clip(uv * 2.0f - 1.0f, sceneDepthValue * 2.0f - 1.0f, 1.0f);
        const glm::vec4 world = frame.inverseViewProjection * clip;
        const glm::vec3 delta = glm::vec3(world) / world.w - frame.cameraPosition;
        const float surfaceDistance = glm::length(delta);
        if (surfaceDistance < 1e-6f)
        {
            return prep;
        }
        prep.valid = true;
        const float distance = std::min(surfaceDistance, constants.maxDistance);
        prep.totalT = std::exp(-constants.density * distance);
        if (constants.directional)
        {
            prep.ray = delta / surfaceDistance;
            prep.stepLength = distance / constants.steps;
            const float tau = constants.density * prep.stepLength;
            prep.stepT = std::exp(-tau);
            // Same stable 1-exp(-tau) and HG model as V0/the GPU shader.
            const float removed = tau < 0.001f
                ? tau * (1.0f - 0.5f * tau + tau * tau / 6.0f)
                : 1.0f - prep.stepT;
            const float cosine = glm::dot(constants.lightDirection, -prep.ray);
            const float denominator = 1.0f + constants.gSquared - constants.twiceG * cosine;
            const float phase = (1.0f - constants.gSquared)
                              / (4.0f * glm::pi<float>() * denominator * std::sqrt(denominator));
            prep.source = frame.lightRadiance * (phase * constants.albedo * removed);
        }
        return prep;
    }

    // Scalar ray march along one ray: the reference the AVX2 code must match.
    template<ShadowMode mode>
    glm::vec3 MarchScalar(const VolumetricFrame& frame, const RayConstants& constants,
                          const Shadows& shadows, const RayPrep& prep)
    {
        glm::vec3 scattered(0.0f);
        float transmittance = 1.0f;
        int cascade = 0;
        for (int sample = 0; sample < constants.steps; ++sample)
        {
            if constexpr (mode == ShadowMode::None)
            {
                scattered += transmittance * prep.source;
            }
            else
            {
                const glm::vec3 position = frame.cameraPosition
                                         + prep.ray * ((sample + 0.5f) * prep.stepLength);
                scattered += transmittance * Visibility<mode>(shadows, position, cascade) * prep.source;
            }
            transmittance *= prep.stepT;
        }
        return scattered;
    }

    glm::vec4 FinishPixel(const RayConstants& constants, glm::vec3 scattered, float totalT)
    {
        scattered += constants.ambientRadiance * (constants.albedo * (1.0f - totalT));
        return glm::vec4(scattered, totalT);
    }

    template<ShadowMode mode>
    void IntegratePixel(const VolumetricFrame& frame, const RayConstants& constants,
                        const Shadows& shadows, int width, int x, float v, size_t pixel,
                        std::span<const float> sceneDepth, std::span<glm::vec4> output)
    {
        output[pixel] = glm::vec4(0.0f, 0.0f, 0.0f, 1.0f);
        const RayPrep prep = PrepareRay(frame, constants, width, x, v, sceneDepth[pixel]);
        if (!prep.valid)
        {
            return;
        }
        glm::vec3 scattered(0.0f);
        if (constants.directional)
        {
            scattered = MarchScalar<mode>(frame, constants, shadows, prep);
        }
        output[pixel] = FinishPixel(constants, scattered, prep.totalT);
    }

    // One image row. Rows never read or write each other's output, which makes
    // this the unit of work handed to OpenMP threads.
    template<ShadowMode mode>
    void IntegrateRow(const VolumetricFrame& frame, const RayConstants& constants,
                      const Shadows& shadows, int width, int height, int y,
                      std::span<const float> sceneDepth, std::span<glm::vec4> output)
    {
        const float v = (float(y) + 0.5f) / height;
        size_t pixel = size_t(y) * width;
        for (int x = 0; x < width; ++x, ++pixel)
        {
            IntegratePixel<mode>(frame, constants, shadows, width, x, v, pixel, sceneDepth, output);
        }
    }

#if VOLUMETRICS_AVX2
    bool CpuHasAvx2()
    {
#if defined(_MSC_VER)
        int info[4];
        __cpuid(info, 0);
        if (info[0] < 7)
        {
            return false;
        }
        __cpuid(info, 1);
        const bool hasOsXsave = (info[2] & (1 << 27)) != 0;
        const bool hasAvx = (info[2] & (1 << 28)) != 0;
        if (!hasOsXsave || !hasAvx)
        {
            return false;
        }
        // The operating system must also save the YMM registers.
        if ((_xgetbv(0) & 6) != 6)
        {
            return false;
        }
        __cpuidex(info, 7, 0);
        return (info[1] & (1 << 5)) != 0;
#else
        return __builtin_cpu_supports("avx2") != 0;
#endif
    }

    bool Avx2Available()
    {
        static const bool available = CpuHasAvx2();
        return available;
    }

    // (c0*x + c1*y) + (c2*z + c3): same operation order as the scalar affine path.
    VOLUMETRICS_AVX2_TARGET
    inline __m256 AffineComponent(const __m256* c, __m256 x, __m256 y, __m256 z)
    {
        return _mm256_add_ps(_mm256_add_ps(_mm256_mul_ps(c[0], x), _mm256_mul_ps(c[1], y)),
                             _mm256_add_ps(_mm256_mul_ps(c[2], z), c[3]));
    }

    // Ray march for eight pixels at once (Affine shadow mode only). Lane i holds
    // pixel i. Every lane performs exactly the scalar operations in the same order.
    VOLUMETRICS_AVX2_TARGET
    void MarchBlockAvx2(const VolumetricFrame& frame, const RayConstants& constants,
                        const Shadows& shadows, const RayPrep (&prep)[8],
                        glm::vec3 (&scattered)[8])
    {
        alignas(32) float rayX[8], rayY[8], rayZ[8], stepLength[8], stepT[8];
        alignas(32) float sourceX[8], sourceY[8], sourceZ[8];
        alignas(32) int validLane[8];
        for (int i = 0; i < 8; ++i)
        {
            rayX[i] = prep[i].ray.x;
            rayY[i] = prep[i].ray.y;
            rayZ[i] = prep[i].ray.z;
            stepLength[i] = prep[i].stepLength;
            stepT[i] = prep[i].stepT;
            sourceX[i] = prep[i].source.x;
            sourceY[i] = prep[i].source.y;
            sourceZ[i] = prep[i].source.z;
            validLane[i] = prep[i].valid ? -1 : 0;
        }
        const __m256 rayXv = _mm256_load_ps(rayX);
        const __m256 rayYv = _mm256_load_ps(rayY);
        const __m256 rayZv = _mm256_load_ps(rayZ);
        const __m256 stepLengthV = _mm256_load_ps(stepLength);
        const __m256 stepTV = _mm256_load_ps(stepT);
        const __m256 sourceXv = _mm256_load_ps(sourceX);
        const __m256 sourceYv = _mm256_load_ps(sourceY);
        const __m256 sourceZv = _mm256_load_ps(sourceZ);
        const __m256 validMask = _mm256_castsi256_ps(
            _mm256_load_si256(reinterpret_cast<const __m256i*>(validLane)));

        const __m256 cameraX = _mm256_set1_ps(frame.cameraPosition.x);
        const __m256 cameraY = _mm256_set1_ps(frame.cameraPosition.y);
        const __m256 cameraZ = _mm256_set1_ps(frame.cameraPosition.z);
        const __m256 rowX = _mm256_set1_ps(shadows.viewZ.x);
        const __m256 rowY = _mm256_set1_ps(shadows.viewZ.y);
        const __m256 rowZ = _mm256_set1_ps(shadows.viewZ.z);
        const __m256 rowW = _mm256_set1_ps(shadows.viewZ.w);

        __m256 splits[4];
        __m256 columnX[4][4], columnY[4][4], columnZ[4][4];
        for (int k = 0; k < 4; ++k)
        {
            splits[k] = _mm256_set1_ps(shadows.splits[k]);
            for (int c = 0; c < 4; ++c)
            {
                columnX[k][c] = _mm256_set1_ps(shadows.cascades[k].columns[c].x);
                columnY[k][c] = _mm256_set1_ps(shadows.cascades[k].columns[c].y);
                columnZ[k][c] = _mm256_set1_ps(shadows.cascades[k].columns[c].z);
            }
        }

        const __m256 signMask = _mm256_set1_ps(-0.0f);
        const __m256 zero = _mm256_setzero_ps();
        const __m256 half = _mm256_set1_ps(0.5f);
        const __m256 one = _mm256_set1_ps(1.0f);
        const __m256 textureWidth = _mm256_set1_ps(shadows.textureWidth);
        const __m256 textureHeight = _mm256_set1_ps(shadows.textureHeight);
        const __m256 bias = _mm256_set1_ps(shadows.bias);
        const __m256i maxX = _mm256_set1_epi32(shadows.maxX);
        const __m256i maxY = _mm256_set1_epi32(shadows.maxY);
        const __m256i rowStride = _mm256_set1_epi32(shadows.width);
        const __m256i layerSize = _mm256_set1_epi32(shadows.width * (shadows.maxY + 1));
        const __m256i lastCascade = _mm256_set1_epi32(3);
        const __m256i four = _mm256_set1_epi32(4);
        const float* depthBase = shadows.cascades[0].depth;

        __m256 transmittance = one;
        __m256 sumX = zero;
        __m256 sumY = zero;
        __m256 sumZ = zero;

        for (int sample = 0; sample < constants.steps; ++sample)
        {
            const __m256 t = _mm256_mul_ps(_mm256_set1_ps(sample + 0.5f), stepLengthV);
            const __m256 px = _mm256_add_ps(cameraX, _mm256_mul_ps(rayXv, t));
            const __m256 py = _mm256_add_ps(cameraY, _mm256_mul_ps(rayYv, t));
            const __m256 pz = _mm256_add_ps(cameraZ, _mm256_mul_ps(rayZv, t));

            const __m256 viewDepth = _mm256_xor_ps(signMask,
                _mm256_add_ps(_mm256_add_ps(_mm256_mul_ps(rowX, px), _mm256_mul_ps(rowY, py)),
                              _mm256_add_ps(_mm256_mul_ps(rowZ, pz), rowW)));

            // For sorted splits the cascade is the number of splits below viewDepth.
            __m256i cascade = _mm256_setzero_si256();
            for (int k = 0; k < 4; ++k)
            {
                const __m256 above = _mm256_cmp_ps(viewDepth, splits[k], _CMP_GT_OQ);
                cascade = _mm256_sub_epi32(cascade, _mm256_castps_si256(above));
            }
            const __m256 beyondLast = _mm256_castsi256_ps(_mm256_cmpeq_epi32(cascade, four));
            const __m256i cascadeIndex = _mm256_min_epi32(cascade, lastCascade);

            // Select each lane's cascade matrix columns.
            __m256 cx[4], cy[4], cz[4];
            for (int c = 0; c < 4; ++c)
            {
                cx[c] = columnX[0][c];
                cy[c] = columnY[0][c];
                cz[c] = columnZ[0][c];
            }
            for (int k = 1; k < 4; ++k)
            {
                const __m256 isCascade = _mm256_castsi256_ps(
                    _mm256_cmpeq_epi32(cascadeIndex, _mm256_set1_epi32(k)));
                for (int c = 0; c < 4; ++c)
                {
                    cx[c] = _mm256_blendv_ps(cx[c], columnX[k][c], isCascade);
                    cy[c] = _mm256_blendv_ps(cy[c], columnY[k][c], isCascade);
                    cz[c] = _mm256_blendv_ps(cz[c], columnZ[k][c], isCascade);
                }
            }

            const __m256 clipX = AffineComponent(cx, px, py, pz);
            const __m256 clipY = AffineComponent(cy, px, py, pz);
            const __m256 clipZ = AffineComponent(cz, px, py, pz);
            const __m256 u = _mm256_add_ps(_mm256_mul_ps(clipX, half), half);
            const __m256 w = _mm256_add_ps(_mm256_mul_ps(clipY, half), half);
            const __m256 d = _mm256_add_ps(_mm256_mul_ps(clipZ, half), half);

            // Ordered comparisons are false for NaN, so such a lane never gathers.
            __m256 inside = _mm256_and_ps(_mm256_cmp_ps(u, zero, _CMP_GE_OQ),
                                          _mm256_cmp_ps(u, one, _CMP_LT_OQ));
            inside = _mm256_and_ps(inside, _mm256_and_ps(_mm256_cmp_ps(w, zero, _CMP_GE_OQ),
                                                         _mm256_cmp_ps(w, one, _CMP_LT_OQ)));
            inside = _mm256_and_ps(inside, _mm256_and_ps(_mm256_cmp_ps(d, zero, _CMP_GE_OQ),
                                                         _mm256_cmp_ps(d, one, _CMP_LE_OQ)));
            const __m256 lookup = _mm256_and_ps(inside, _mm256_andnot_ps(beyondLast, validMask));

            const __m256i texelX = _mm256_min_epi32(
                _mm256_cvttps_epi32(_mm256_mul_ps(u, textureWidth)), maxX);
            const __m256i texelY = _mm256_min_epi32(
                _mm256_cvttps_epi32(_mm256_mul_ps(w, textureHeight)), maxY);
            const __m256i index = _mm256_add_epi32(
                _mm256_add_epi32(_mm256_mullo_epi32(cascadeIndex, layerSize),
                                 _mm256_mullo_epi32(texelY, rowStride)),
                texelX);
            const __m256 stored = _mm256_mask_i32gather_ps(zero, depthBase, index, lookup, 4);
            const __m256 lit = _mm256_cmp_ps(_mm256_sub_ps(d, bias), stored, _CMP_LE_OQ);
            const __m256 visibility = _mm256_blendv_ps(one, _mm256_and_ps(lit, one), lookup);

            const __m256 weight = _mm256_mul_ps(transmittance, visibility);
            sumX = _mm256_add_ps(sumX, _mm256_mul_ps(weight, sourceXv));
            sumY = _mm256_add_ps(sumY, _mm256_mul_ps(weight, sourceYv));
            sumZ = _mm256_add_ps(sumZ, _mm256_mul_ps(weight, sourceZv));
            transmittance = _mm256_mul_ps(transmittance, stepTV);
        }

        alignas(32) float outX[8], outY[8], outZ[8];
        _mm256_store_ps(outX, sumX);
        _mm256_store_ps(outY, sumY);
        _mm256_store_ps(outZ, sumZ);
        for (int i = 0; i < 8; ++i)
        {
            scattered[i] = glm::vec3(outX[i], outY[i], outZ[i]);
        }
    }

    // Same result as IntegrateRow<Affine>, eight pixels per step of the x loop.
    VOLUMETRICS_AVX2_TARGET
    void IntegrateRowAvx2(const VolumetricFrame& frame, const RayConstants& constants,
                          const Shadows& shadows, int width, int height, int y,
                          std::span<const float> sceneDepth, std::span<glm::vec4> output)
    {
        const float v = (float(y) + 0.5f) / height;
        size_t pixel = size_t(y) * width;
        int x = 0;
        for (; x + 8 <= width; x += 8, pixel += 8)
        {
            RayPrep prep[8];
            glm::vec3 scattered[8] = {};
            for (int lane = 0; lane < 8; ++lane)
            {
                prep[lane] = PrepareRay(frame, constants, width, x + lane, v, sceneDepth[pixel + lane]);
            }
            if (constants.directional)
            {
                MarchBlockAvx2(frame, constants, shadows, prep, scattered);
            }
            for (int lane = 0; lane < 8; ++lane)
            {
                output[pixel + lane] = prep[lane].valid
                    ? FinishPixel(constants, scattered[lane], prep[lane].totalT)
                    : glm::vec4(0.0f, 0.0f, 0.0f, 1.0f);
            }
        }
        // Remaining pixels (width not a multiple of eight) use the scalar path.
        for (; x < width; ++x, ++pixel)
        {
            IntegratePixel<ShadowMode::Affine>(frame, constants, shadows, width, x, v, pixel,
                                               sceneDepth, output);
        }
    }
#endif

    // Number of threads actually used. Without OpenMP support this is always 1.
    int ResolveThreadCount(int requested, int rows)
    {
#if defined(_OPENMP)
        const int available = requested > 0 ? requested : omp_get_max_threads();
        return std::clamp(available, 1, std::max(rows, 1));
#else
        (void)requested;
        (void)rows;
        return 1;
#endif
    }

    template<ShadowMode mode>
    void IntegratePixels(const VolumetricFrame& frame, const VolumetricSettings& settings,
                         int width, int height, std::span<const float> sceneDepth,
                         std::span<glm::vec4> output, const Shadows& shadows)
    {
        const RayConstants constants = PrepareRayConstants(frame, settings);
        bool useAvx2 = false;
#if VOLUMETRICS_AVX2
        useAvx2 = mode == ShadowMode::Affine && settings.simd && Avx2Available();
#endif
        auto integrateRow = [&](int y)
        {
#if VOLUMETRICS_AVX2
            if constexpr (mode == ShadowMode::Affine)
            {
                if (useAvx2)
                {
                    IntegrateRowAvx2(frame, constants, shadows, width, height, y, sceneDepth, output);
                    return;
                }
            }
#endif
            IntegrateRow<mode>(frame, constants, shadows, width, height, y, sceneDepth, output);
        };
        (void)useAvx2;

        const int threads = ResolveThreadCount(settings.threads, height);
        if (threads <= 1)
        {
            // Sequential path: one thread, rows in order.
            for (int y = 0; y < height; ++y)
            {
                integrateRow(y);
            }
            return;
        }

#if defined(_OPENMP)
        if (settings.schedule == ParallelSchedule::Dynamic)
        {
            const int chunk = std::max(settings.dynamicChunk, 1);
            #pragma omp parallel for schedule(dynamic, chunk) num_threads(threads)
            for (int y = 0; y < height; ++y)
            {
                integrateRow(y);
            }
        }
        else
        {
            #pragma omp parallel for schedule(static) num_threads(threads)
            for (int y = 0; y < height; ++y)
            {
                integrateRow(y);
            }
        }
#endif
    }
}

void VolumetricCPU::Integrate(const VolumetricFrame& frame, const VolumetricSettings& settings,
                             int width, int height, std::span<const float> sceneDepth,
                             std::span<const float> shadowDepth, std::span<glm::vec4> output)
{
    const size_t count = size_t(std::max(width, 0)) * std::max(height, 0);
    const bool shadowed = settings.shadows && frame.hasShadows;
    if (sceneDepth.size() != count || output.size() != count ||
        (shadowed && (frame.shadowWidth <= 0 || frame.shadowHeight <= 0 ||
         shadowDepth.size() != size_t(frame.shadowWidth) * frame.shadowHeight * 4)))
    {
        throw std::invalid_argument("Invalid volumetric image dimensions");
    }
    if (count == 0)
    {
        return;
    }
    if (std::max(settings.density, 0.0f) == 0.0f)
    {
        std::fill(output.begin(), output.end(), glm::vec4(0.0f, 0.0f, 0.0f, 1.0f));
        return;
    }
    // Dispatch once per integration, not for every ray-marching sample.
    if (!shadowed || std::clamp(settings.scatteringAlbedo, 0.0f, 1.0f) == 0.0f ||
        frame.lightRadiance == glm::vec3(0.0f))
    {
        IntegratePixels<ShadowMode::None>(frame, settings, width, height, sceneDepth, output, Shadows{});
    }
    else
    {
        const auto shadows = PrepareShadows(frame, settings.shadowBias, shadowDepth);
        if (HasAffineOrderedShadows(frame))
        {
            IntegratePixels<ShadowMode::Affine>(frame, settings, width, height, sceneDepth, output, shadows);
        }
        else
        {
            IntegratePixels<ShadowMode::General>(frame, settings, width, height, sceneDepth, output, shadows);
        }
    }
}
