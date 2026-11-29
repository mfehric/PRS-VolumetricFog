# V4 — AVX2 vektorizacija (8 piksela odjednom)

## 1. Šta je promijenjeno

[V3](../v3/README.md) koristi sva jezgra, ali svaka nit i dalje računa jedan piksel po
jedan. VTune je pokazao da je Core Bound oko 30% i da je vektorski kapacitet FPU-a samo
12,6%. V4 dodaje AVX2 put u [Lighting.cpp](../../volumetrics/src/Lighting.cpp):

- **Osam susjednih piksela istovremeno.** Traka (lane) `i` u AVX2 registru je piksel `i`.
  Vektorizovana je petlja od 64 koraka ray marchinga u `MarchBlockAvx2`: pozicija na zraci,
  dubina u pogledu, izbor kaskade, afina transformacija u prostor sjene, provjera granica,
  čitanje shadow mape (`gather`) i akumulacija raspršenja.
- **Priprema zrake ostaje skalarna** i dijeli se s skalarnim kodom (`PrepareRay`).
  Račun po pikselu (unprojekcija, `exp`, fazna funkcija) postoji na jednom mjestu.
- **Bez FMA.** Množenje i sabiranje su odvojene instrukcije, pa je svaki korak zaokruživanja
  isti kao u skalarnom kodu. Zato je rezultat **bit-identičan**.
- **Izbor kaskade bez grananja.** Za sortirane granice kaskada je broj granica manjih od
  dubine, što daje isti rezultat kao skalarna petlja koja pamti prethodnu kaskadu.
- **Samo za `Affine` mod sjena** (zrake kroz direktno svjetlo s kaskadnim sjenama), koji
  koristi workload. Modovi bez sjena i općeniti (projektivni) put ostaju skalarni.
- **Preostali pikseli** u redu (širina koja nije višekratnik od 8) računaju se skalarno.
- **Pokreće se samo ako procesor podržava AVX2** (provjera u toku rada, uključujući
  podršku operativnog sistema za YMM registre). Inače radi skalarni kod. Nema posebnih
  kompajlerskih zastavica: MSVC ne treba ništa, a GCC/Clang koriste `target("avx2")` na
  pojedinim funkcijama.

Nova postavka `VolumetricSettings::simd` (zadano `true`) i opcija benchmarka `--simd 0|1`.
Zadano u benchmarku je `--simd 0`, pa stare komande i dalje reproduciraju V1 do V3. CSV ima
novu kolonu `simd` na kraju.

## 2. Tačnost

- Checksum po iteraciji je `251039.454404801654` u svih 5 mjerenih konfiguracija, isti kao
  u V1 do V3.
- `VolumetricCPUTests` poredi AVX2 sa skalarnim izlazom bit po bit: sam AVX2, AVX2 uz 4 niti
  OpenMP-a, i širine 1, 7, 9 i 75 (skalarni rep). Svi testovi prolaze (3/3 u `ctest`).

## 3. Mjerenje

Intel Core i7-10510U (4 fizička jezgra / 8 logičkih), Windows 10, MSVC Release, na punjaču,
plan napajanja Balanced, ostali programi ugašeni. Workload `window-room-v1`, 240 × 180,
64 koraka, shadow mape 1024², 5 zagrijavanja i **1000 iteracija**. Sirovi CSV-ovi su u
[results/](results/). Ubrzanje je odnos prosjeka prema prvom redu (1 nit, bez SIMD-a).

| Niti | Raspored | SIMD | Prosjek | Medijan | Ubrzanje |
| ---: | --- | --- | ---: | ---: | ---: |
| 1 | – | ne | 37,533 ms | 36,628 ms | 1,00× |
| 1 | – | AVX2 | 16,187 ms | 15,918 ms | 2,32× |
| 4 | dynamic | AVX2 | 5,069 ms | 4,980 ms | 7,40× |
| 8 | static | AVX2 | 4,334 ms | 3,673 ms | 8,66× |
| 8 | dynamic | AVX2 | 3,914 ms | 3,649 ms | 9,59× |

Za poređenje, iz [V3](../v3/README.md): 8 niti bez SIMD-a, `dynamic`, je 10,153 ms. SIMD na
njemu daje dodatnih 2,59× (10,153 → 3,914 ms), ali iz druge serije mjerenja.

### Zapažanja

- AVX2 na jednoj niti daje 2,32×, što je manje od teorijskih 8×. Moguće objašnjenje je da
  priprema zrake po pikselu ostaje skalarna (`exp`, `sqrt`, dijeljenja), a `gather` i
  biranje kaskade su skuplji od običnih instrukcija. Nije posebno mjereno (treba VTune).
- SIMD i OpenMP se množe skoro u cijelosti: 2,32× × 3,60× je oko 8,4×, izmjereno je 9,59×.
- Sve zajedno, jedan kadar od 240 × 180 sa 64 koraka je 3,9 ms, odnosno oko 255 kadrova u
  sekundi (sa 37,5 ms ili 27 kadrova u sekundi sekvencijalno).

### Intel VTune — Microarchitecture Exploration (8 niti, dynamic, AVX2)

Isti procesor, VTune 2024.3, `--threads 8 --schedule dynamic --simd 1`, **1000 iteracija**,
isto kao [V3](../v3/README.md#intel-vtune--microarchitecture-exploration-8-niti-dynamic-bez-simd-a),
pa su ukupne vrijednosti direktno uporedive. Komanda se vidi u
[Collection info](screenshots/v4-intel-uarch-3-collection-info.png). Jedno pokretanje.

| Metrika | V3 (`--simd 0`) | V4 (`--simd 1`) | Promjena |
| --- | ---: | ---: | ---: |
| Elapsed time | 10,17 s | 4,33 s | 2,35× brže |
| Clockticks | 252,3 mlrd | 99,2 mlrd | 2,54× manje |
| Instructions retired | 365,0 mlrd | 88,5 mlrd | 4,13× manje |
| CPI | 0,691 | 1,121 | |
| **Vector Capacity Usage (FPU)** | 12,6% (V1/V2) | **76,8%** | |
| Retiring | 72,6% | 59,0% | |
| Front-End Bound | 14,9% | 13,3% | |
| Back-End Bound | 10,8% | 26,9% | |
| Memory Bound | do 2,1% | 7,9% | |
| Core Bound | 8,7% | 19,0% | |
| Efektivno fizičkih jezgara | 3,45 od 4 (86,3%) | 3,11 od 4 (77,7%) | |
| Prosječna frekvencija | 3,5 GHz | 3,5 GHz | |

- **Vektorski kapacitet FPU-a** je sa 12,6% porastao na **76,8%**. To je cilj ove izmjene.
- **Instrukcija je 4,1× manje**, a vrijeme je 2,35× kraće (uključuje oko 0,8 s jednonitne
  pripreme, vidi dolje).
- **CPI je porastao** (0,69 → 1,12): vektorske instrukcije i `gather` su skuplje od
  skalarnih, ali ih ima puno manje. Zato je ukupni broj ciklusa 2,54× manji.
- **Memory Bound i Core Bound su porasli** (7,9% i 19,0%). Moguće objašnjenje je čitanje
  shadow mape preko `gather` instrukcije. Nije posebno provjereno.
- **Iskorištenost jezgara je pala** (86,3% → 77,7%). Histogram pokazuje oko 0,7 s na jednom
  procesoru: to je jednonitna priprema workloada (oko 0,8 s), koja sada čini oko petinu
  ukupnih 4,33 s (Amdahlov zakon). Kernel sam i dalje koristi sve niti.
- **Bottom-up:** `MarchBlockAvx2` je glavna funkcija (17,7 s zbira CPU vremena svih niti).
  Ispod nje se vide odvojeni redovi `AffineComponent` (tri reda, oko 2,7 s zbirno), što
  znači da pomoćna funkcija nije inlinana, pa je to jasna sljedeća mikro-optimizacija.
  Slijede `expf` i `PrepareRay` (skalarna priprema zrake), `NtYieldExecution` (OpenMP niti
  koje čekaju) i `benchmark::Checksum` (izvan mjerenja kernela).
- VTune crveno označava metrike koje prelaze njegove pragove (npr. CPI iznad 1, Heavy
  Operations, Core Bound). Pragovi ne zavise od plana napajanja. Plan napajanja mijenja
  frekvenciju, odnosno trajanje, a ne udio ciklusa po kategorijama.

Screenshotovi (`screenshots/`): [Summary](screenshots/v4-intel-uarch-1-summary.png),
[CPU utilization](screenshots/v4-intel-uarch-2-cpu-utilization.png),
[Collection info](screenshots/v4-intel-uarch-3-collection-info.png),
[Bottom-up](screenshots/v4-intel-uarch-4-bottomup.png).

## 4. Ograničenja

- Jedna serija od 1000 iteracija po konfiguraciji. Standardna devijacija iteracije je
  oko 1,5 do 3,7 ms, pa razlike od nekoliko procenata nisu pouzdane.
- Plan napajanja je bio Balanced, ne Best performance.
- Samo `Affine` put je vektorizovan. Općeniti put (neuređene granice, projektivne matrice)
  i mod bez sjena ostaju skalarni.
- Rezultati se odnose samo na ovu mašinu i MSVC. GCC/Clang put nije preveden ni testiran.
- VTune je jedno pokretanje po verziji. Plan napajanja tokom VTune pokretanja nije
  zabilježen (Windows klizač), što može utjecati na frekvenciju (3,3 do 4,3 GHz kroz verzije).

## 5. Sljedeće

1. Inlinati `AffineComponent` (na MSVC-u `__forceinline`), jer se u profilu vidi kao
   zasebna funkcija.
2. Moguće varijante: FMA (brže, ali mijenja zaokruživanje, pa bi trebala tolerancija
   `1e-5` kako je ranije planirano), AVX-512 na procesorima koji ga imaju.
3. Vektorizovati i pripremu zrake (`exp`, fazna funkcija), jer `expf` i `PrepareRay` ostaju
   skalarni.
