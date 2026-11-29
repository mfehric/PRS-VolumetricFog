# V3 — OpenMP paralelizacija po redovima slike

## 1. Šta je promijenjeno

[V2](../v2/README.md) računa sve piksele jednom niti. VTune je pokazao da se koristi
samo 0,98 od 4 fizička jezgra (Effective Physical Core Utilization 24,5%). V3 dijeli
redove slike na OpenMP niti. Matematika je i dalje na **jednom mjestu**, u
[Lighting.cpp](../../volumetrics/src/Lighting.cpp):

- `IntegrateRow<mode>` računa jedan red slike, istim izrazima kao V2. Redovi ne čitaju
  niti pišu tuđi izlaz, pa je red jedinica posla za nit.
- `RayConstants` čuva vrijednosti koje su iste za sve piksele (gustoća, albedo, HG
  parametri, ambijentalno svjetlo). Računaju se jednom, a niti ih samo čitaju.
- `IntegratePixels<mode>` samo raspoređuje redove: `#pragma omp parallel for` sa
  `schedule(static)` ili `schedule(dynamic, chunk)` i `num_threads(n)`. Za `threads <= 1`
  (ili bez OpenMP-a) ide obična petlja, kao u V2.
- Indeks piksela se računa iz reda (`y * width`), a ne kao zajednički brojač, pa nema
  dijeljenog promjenljivog stanja između niti.

Novi parametri u `VolumetricSettings`: `threads` (0 = OpenMP zadano, 1 = sekvencijalno),
`schedule` (`Static` ili `Dynamic`) i `dynamicChunk` (broj redova po komadu za `Dynamic`).
Zadano je `threads = 0`, pa renderer demo koristi sve niti.

CMake opcija `VOLUMETRICS_OPENMP` (zadano ON) povezuje `OpenMP::OpenMP_CXX`. Ako OpenMP
nije pronađen, kod radi na jednoj niti. Pod MSVC-om je to OpenMP 2.0 (`/openmp`), a
izvršni fajl treba OpenMP runtime (`vcomp140.dll`, dolazi s Visual C++ runtimeom).

Benchmark ima nove opcije `--threads N`, `--schedule static|dynamic` i `--chunk N`.
Zadano je `--threads 1`, pa stare komande i dalje reproduciraju V1/V2. CSV ima tri nove
kolone na kraju (`threads`, `schedule`, `chunk`).

Kod je preformatiran: svaki `if`, `while` i `for` ima blok sa zagradama, jedna naredba
po redu. Isti stil važi za sav novi kod.

## 2. Tačnost

Svaki piksel se računa istim izrazima kao u V2, pa je rezultat **bit-identičan**.

- Checksum po iteraciji je `251039.454404801654` u svih 6 mjerenih konfiguracija, isti kao
  u V1/V2 serijama na ovoj mašini.
- Test `VolumetricCPUTests` provjerava 2, 3, 4, 7 i 64 niti, oba rasporeda, i traži
  potpuno isti izlaz kao sekvencijalno. Svi testovi prolaze (3/3 u `ctest`).

## 3. Mjerenje

Intel Core i7-10510U (4 fizička jezgra / 8 logičkih), Windows 10, MSVC Release, na punjaču,
plan napajanja Balanced, ostali programi ugašeni. Workload `window-room-v1`, 240 × 180,
64 koraka, shadow mape 1024², 5 zagrijavanja i **1000 iteracija** po konfiguraciji.
Sirovi CSV-ovi su u [results/](results/). Ubrzanje je `prosjek(1 nit) / prosjek(n niti)`,
efikasnost je ubrzanje podijeljeno brojem niti.

| Niti | Raspored | Prosjek | Medijan | Ubrzanje | Efikasnost |
| ---: | --- | ---: | ---: | ---: | ---: |
| 1 | – | 36,597 ms | 35,684 ms | 1,00× | 100% |
| 2 | static | 18,853 ms | 17,916 ms | 1,94× | 97% |
| 4 | static | 15,425 ms | 15,798 ms | 2,37× | 59% |
| 8 | static | 10,362 ms | 9,390 ms | 3,53× | 44% |
| 4 | dynamic | 13,563 ms | 12,661 ms | 2,70× | 68% |
| 8 | dynamic | 10,153 ms | 9,975 ms | 3,60× | 45% |

### Zapažanja

- Dvije niti daju skoro idealno ubrzanje (1,94×).
- Procesor ima 4 fizička jezgra. Osam niti znači hyperthreading, pa je 3,6× na 8 niti
  oko 90% onoga što bi 4 jezgra idealno dala. Ovo je tumačenje, nije posebno mjereno.
- `dynamic` je bolji od `static` na 4 niti (2,70× naspram 2,37×). Moguće objašnjenje je
  neravnomjeran trošak redova (redovi s osvijetljenim prozorima rade više uzoraka), pa
  `static` blokovi nisu jednako teški. Nije posebno provjereno.
- Na 8 niti su `static` i `dynamic` praktično isti.

### Intel VTune — Microarchitecture Exploration (8 niti, dynamic, bez SIMD-a)

Isti procesor, VTune 2024.3, `--threads 8 --schedule dynamic --simd 0`, 1000 iteracija
(komanda se vidi u [Collection info](screenshots/v3-intel-uarch-3-collection-info.png)).
Jedno pokretanje, vrijednosti su indikativne. Upoređeno s [V1/V2](../v2/README.md).

| Metrika | V1 | V2 | V3 |
| --- | ---: | ---: | ---: |
| Elapsed time | 39,08 s | 35,26 s | 10,17 s |
| Instructions retired | 411,4 mlrd | 352,3 mlrd | 365,0 mlrd |
| Efektivno fizičkih jezgara | 0,98 od 4 | 0,98 od 4 | **3,45 od 4 (86,3%)** |
| Efektivno logičkih jezgara | – | – | 6,87 od 8 (85,8%) |
| Retiring | 64,3% | 60,1% | 72,6% |
| Front-End Bound | 0,8% | 0,9% | 14,9% |
| Back-End Bound | 32,7% | 36,6% | 10,8% |
| Core Bound | 29,5% | 34,0% | 8,7% |
| Prosječna frekvencija | 4,3 GHz | 4,2 GHz | 3,5 GHz |

- **Iskorištenost jezgara** je sa 0,98 porasla na 3,45 od 4 fizička jezgra. Histogram je
  pomaknut na 7 do 8 istovremeno aktivnih logičkih procesora (u V1/V2 je bio na 1). To je
  glavni rezultat paralelizacije.
- Samo je početak (oko 0,8 s) jednonitan: to je priprema workloada, koja je izvan mjerenja
  kernela.
- Core Bound je pao na 8,7%, a Back-End Bound na 10,8%. Front-End Bound je porastao na
  14,9%. Moguće objašnjenje je da dvije niti na istom fizičkom jezgru (hyperthreading)
  dijele front-end, ali to nije provjereno.
- Prosječna frekvencija je pala na 3,5 GHz (sa 4,2 do 4,3 GHz), što je očekivano pri
  opterećenju svih jezgara i djelimično objašnjava zašto je ubrzanje manje od broja niti.
- Broj instrukcija je približno isti kao u V2 (365,0 naspram 352,3 mlrd), što potvrđuje da
  se isti posao samo dijeli na niti.
- `Visibility` je i dalje glavna funkcija u Bottom-up tabeli (zbir CPU vremena svih niti).
  Vektorski kapacitet i dalje nije iskorišten, što rješava [V4](../v4/README.md).

Screenshotovi (`screenshots/`): [Summary](screenshots/v3-intel-uarch-1-summary.png),
[CPU utilization](screenshots/v3-intel-uarch-2-cpu-utilization.png),
[Collection info](screenshots/v3-intel-uarch-3-collection-info.png),
[Bottom-up](screenshots/v3-intel-uarch-4-bottomup.png).

## 4. Ograničenja

- Jedna serija od 1000 iteracija po konfiguraciji. Standardna devijacija pojedinačne
  iteracije je oko 3 ms (oko 8% prosjeka), pa razlike od nekoliko procenata nisu pouzdane.
- Plan napajanja je bio Balanced, ne Best performance.
- Rezultati se odnose samo na ovu mašinu i MSVC. V0/V1 brojevi (Ryzen, GCC) i V2 CSV-ovi
  (druga mašina) nisu uporedivi s ovom tabelom.
- Vrijeme u tabeli iz poglavlja 3 je mjereno bez profilera. VTune je jedno pokretanje, a
  njegovo trajanje uključuje trošak profilera.

## 5. Sljedeće

1. SIMD (AVX2): vektorski kapacitet je u V1/V2 bio 12,6% ([V4](../v4/README.md)).
2. Inline glm operatora i `std::min` u petlji ray marchinga.
