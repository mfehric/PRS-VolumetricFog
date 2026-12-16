# The Forgotten Shrine

Scena kombinuje proceduralnu geometriju u C++ kodu i šest preuzetih modela.
Svi modeli i teksture nalaze se u [assets/shrine](../../opengl-forward-renderer/assets/shrine/).
Pri pokretanju nije potrebna mrežna veza.

## Preuzeti modeli

Mint i [Poly Haven](https://polyhaven.com/license) objavili su sljedeće modele
pod licencom [CC0 1.0](https://creativecommons.org/publicdomain/zero/1.0/).
Svaki link u prvoj koloni vodi na originalni model. Raspored, veličine,
orijentacije i položaji očiju definisani su u
[ShrineModels.h](../../opengl-forward-renderer/test-app/src/VolumetricScenes/ShrineModels.h).

| Model i izvor | Broj u sceni | Položaj i prilagodbe |
| --- | ---: | --- |
| [Black Wolf · Mint](https://mint.gg/free-3d-models/black-wolf) | 5 | Na stijenama uz obalu. Crvene oči i sjaj u magli postavljeni su preko izvornih očiju. |
| [Ghost Woman in White Dress · Mint](https://mint.gg/free-3d-models/ghost-woman-in-white-dress) | 2 | Jedan duh lebdi na početku mosta, drugi nad jezerom. Kroz kosu se vide crvene oči s kratkim snopovima. |
| [Japanese Maple Tree · Mint](https://mint.gg/free-3d-models/japanese-maple-tree) | 4 | Uz prilaz, na otočiću i na udaljenijoj obali. |
| [Red Japanese Maple · Mint](https://mint.gg/free-3d-models/red-japanese-maple) | 3 | Uz ulaz, na lijevoj obali i pokraj hrama. |
| [Rock Moss Set 02 · Poly Haven](https://polyhaven.com/a/rock_moss_set_02) | 19 | Sedam oblika stijena na prilazu i uz vodu. Pet širih stijena služi kao oslonac vukovima. |
| [Fern 02 · Poly Haven](https://polyhaven.com/a/fern_02) | 14 grupa | Četiri oblika paprati po grupi. Rastu uz stazu, na otočićima i uz stepenice. |

Modeli iz Minta raspakovani su iz GLB datoteka u glTF, binarni zapis geometrije
i izvorne JPG teksture. Poly Haven modeli koriste 1K mape. Stijene imaju zasebne
oznake materijala da bi ih Assimp zadržao kao pojedinačne mreže. Sve koriste
iste teksture. Paprat ima trokute okrenute na obje strane i zasebnu masku
[alpha.png](../../opengl-forward-renderer/assets/shrine/models/fern_02/alpha.png).
[fern.frag](../../opengl-forward-renderer/assets/shrine/fern.frag) odbacuje
prozirne dijelove listova. Paprat prima sjene, a bacanje sjena je isključeno
jer zajednički prolaz za sjene ne čita tu masku.

## Proceduralni modeli i geometrija

| Dio scene | Kako je izrađen | Izvorni kod |
| --- | --- | --- |
| Hram i prilaz | Dva nivoa krova, crijep, grede, stubovi, prozorske rešetke, vrata i stepenice | [ShrineArchitecture.h](../../opengl-forward-renderer/test-app/src/VolumetricScenes/ShrineArchitecture.h) |
| Torii kapije i most | Zakrivljene grede, uže s papirnim ukrasima, daske i ograde duž krivulje | [ShrineArchitecture.h](../../opengl-forward-renderer/test-app/src/VolumetricScenes/ShrineArchitecture.h) |
| Rasvjeta | Viseći crveni i žuti lampioni, kamene lampe na prilazu i dvije lampe u stilu japanskog tōrō lampiona uz stepenice. Svaka od te dvije lampe ima jedan kružni prozor i jedan usmjereni snop | [ShrineArchitecture.h](../../opengl-forward-renderer/test-app/src/VolumetricScenes/ShrineArchitecture.h) |
| Šuma i obala | Reljef, stijene, stabla, grane i krošnje nastaju pomoću funkcije visine i generatora sa stalnim početnim stanjem | [ShrineForest.h](../../opengl-forward-renderer/test-app/src/VolumetricScenes/ShrineForest.h) i [ShrineGeometry.h](../../opengl-forward-renderer/test-app/src/VolumetricScenes/ShrineGeometry.h) |
| Čuvar hrama, udaljeni vukovi i bundeve | Lutka koja prati kameru, deset silueta s crvenim očima u dubini šume i šest izrezbarenih bundeva | [ShrineHaunt.h](../../opengl-forward-renderer/test-app/src/VolumetricScenes/ShrineHaunt.h) |
| Kamena staza, opalo lišće i plutajući lampioni | Raspored ploča, listova i drvenih postolja na vodi | [ForgottenShrineScene.cpp](../../opengl-forward-renderer/test-app/src/VolumetricScenes/ForgottenShrineScene.cpp) |
| Jezero i noćno nebo | Ploha vode i geometrija neba koriste shader koji računa valove, odsjaje, oblake i mjesečev disk | [night.frag](../../opengl-forward-renderer/assets/shrine/night.frag) |

Lutka pred hramom ima **18.295 vrhova i 31.700 trokuta**. Prethodna verzija imala je
3.644 vrha i 2.016 trokuta. Brojevi obuhvataju tijelo, odjeću, kosu, masku i
oči u mrežama materijala, bez prozirnih slojeva za sjaj i snopove.

## Pokret glave pred vratima hrama

Za demonstraciju pritisnuti **End**, prići hramu tipkom **W** i kretati se
lijevo i desno tipkama **A** i **D**. Samo duh pred vratima prati kameru.
Počinje reagovati na udaljenosti od 12 metara, a unutar 8 metara potpuno
prati pogledom. Glava se iz početnog položaja može okrenuti do 78° u stranu
i 28° gore ili dolje. Pri udaljavanju ili prolasku iza duha vraća se u
početni položaj.

Funkcija `followCamera()` u [ShrineHaunt.h](../../opengl-forward-renderer/test-app/src/VolumetricScenes/ShrineHaunt.h)
računa uglove. [ForgottenShrineScene.cpp](../../opengl-forward-renderer/test-app/src/VolumetricScenes/ForgottenShrineScene.cpp)
primjenjuje istu transformaciju na glavu, oči i njihove snopove.
[hair.vert](../../opengl-forward-renderer/assets/shrine/hair.vert) postepeno
smanjuje okret pramenova od glave prema ramenima. Tijelo ostaje mirno.

## Preuzete teksture

[Poly Haven](https://polyhaven.com/license) objavljuje ove teksture pod licencom
[CC0 1.0](https://creativecommons.org/publicdomain/zero/1.0/). U [assets/shrine](../../opengl-forward-renderer/assets/shrine/)
se za svaki materijal nalaze dvije JPG datoteke rezolucije 1K. Sufiks
`_diff_1k.jpg` označava osnovnu boju, a `_nor_gl_1k.jpg` mapu normala za OpenGL.

| Izvor | Prefiks datoteka | Primjena |
| --- | --- | --- |
| [Bark Brown 02](https://polyhaven.com/a/bark_brown_02) | `bark_brown_02` | Kora stabala, grane i peteljke bundeva |
| [Mossy Rock](https://polyhaven.com/a/mossy_rock) | `mossy_rock` | Tlo, obrasle stijene i dijelovi kamenih lampi |
| [Rock Face 03](https://polyhaven.com/a/rock_face_03) | `rock_face_03` | Kamene ploče, stepenice, lampe i stijene |
| [Rough Wood](https://polyhaven.com/a/rough_wood) | `rough_wood` | Drvene grede, lakirani stubovi, ograde i crveni detalji |
| [Wood Planks](https://polyhaven.com/a/wood_planks) | `wood_planks` | Daske mosta |

Teksture sjaja papira i tkanine na odjeći duhova generišu funkcije
`paperGlow()` i `shroudCloth()` u [ForgottenShrineScene.cpp](../../opengl-forward-renderer/test-app/src/VolumetricScenes/ForgottenShrineScene.cpp).
Ostali materijali koriste boju, hrapavost, metalnost ili emisiju zadanu u kodu.

## Svjetlo i magla

Mjesečina je usmjereno svjetlo za koje volumetrijski modul računa raspršenje
i sjene. Lampe koriste lokalna svjetla renderera. Crvene oči su emisivne površine.
Duhovi imaju po dva kratka crvena snopa u magli, a šumska stvorenja imaju
samo sjaj oko očiju.

[lanterns.vert](../../opengl-forward-renderer/assets/shrine/lanterns.vert) i
[lanterns.frag](../../opengl-forward-renderer/assets/shrine/lanterns.frag)
iscrtavaju lokalni sjaj i snopove kroz prozirne slojeve uz provjeru dubine.
Jačina zavisi od gustoće i albeda raspršenja magle. Kad se magla isključi,
ostaje vidljiva emisivna površina očiju i lampi. Oči ne zauzimaju dodatna
svjetla renderera i ne osvjetljavaju okolne objekte. Lokalni efekti nemaju
vlastite volumetrijske sjene i ne ulaze u mjerenje vremena CPU integracije.
