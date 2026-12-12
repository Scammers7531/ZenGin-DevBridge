[🇵🇱 Polski](D4-VDFS.md) | [🇬🇧 English](D4-VDFS.en.md)

# D4: VDFS i mapowanie nazw źródłowych na skompilowane

Status: BADANIE, NOT IMPLEMENTED. DevBridge nie raportuje dostępności zasobów (tekstur, siatek, animacji). Zasada: brak zasobu nie może być raportowany na podstawie jednego niepotwierdzonego wariantu nazwy.

## Potwierdzone w nagłówkach
- `zFILE` (abstrakcyjny) ma `Exists()` i `Exists(zSTRING const&)`; `zFILE_FILE` (dysk) @0x004433D0; `zFILE_VDFS::Exists(zSTRING const&)` @0x00448DA0, `Exists()` @0x00449020 (archiwa VDFS).
- `zOption.h`: katalogi skompilowane jako enum `DIR_COMPILED_ANIMS`, `DIR_COMPILED_MESHES`, `DIR_COMPILED_SCRIPTS`, `DIR_COMPILED_TEXTURES`.
- Wizualizacja: `zCProgMeshProto::subMeshList`, `zCSubMesh::material`, `zCMaterial::texture`, `GetObjectName()` (używane w `visual_diagnostics`).

## Wiedza społeczności (UNVERIFIED w tym repo, do potwierdzenia eksperymentem)
- Tekstury `NAZWA.TGA` są kompilowane do `NAZWA-C.TEX`; siatki `.3DS` do `.MRM`; modele `.ASC` do `.MDL`/`.MDH`/`.MDM`; animacje do `.MAN`. Skompilowane pliki mogą leżeć w katalogu `_compiled` na dysku lub w archiwum VDFS.
- Kolejność wyszukiwania (dysk przed archiwum) i wielkość liter nie są potwierdzone dla tej instalacji.

## Hipotezy
1. `zFILE_VDFS::Exists(nazwa)` odpowiada na pytanie „czy archiwum VDFS zawiera nazwę"; sprawdzenie dysku wymaga osobnego `zFILE_FILE::Exists`.
2. Pełna odpowiedź „zasób dostępny" to alternatywa po wszystkich wariantach nazwy w obu źródłach.

## Proponowana implementacja
`visual_diagnostics` tryb `resource` (tylko odczyt): wejście `name`; plugin sprawdza listę wariantów (źródłowy + skompilowany + `_compiled/`), w obu źródłach (dysk i VDFS) i zwraca tabelę `{variant, source, exists}` oraz wniosek `available:true|false|unknown`. `unknown`, gdy żaden wariant nie został sprawdzony wiarygodnie. Nigdy nie wnioskuje „brak" z jednego wariantu.

## Eksperyment dla agenta lokalnego (RT-D4)
1. Wybierz 5 znanych tekstur (używane przez widoczny VOb; `visual_diagnostics inspect` poda nazwę `texture`) i 3 siatki.
2. Dla każdej zapisz: nazwę z gry, ręcznie sprawdź w instalacji, czy plik istnieje na dysku (`_work/Data/...` lub `Data/_compiled`) i czy jest w archiwum VDF (narzędzie do podglądu VDF).
3. Zapisz parę (nazwa w grze → rzeczywisty plik i miejsce). To wyznacza regułę mapowania i kolejność wyszukiwania.
4. Dopiero z regułą zaimplementować tryb `resource` i porównać jego wynik z ręczną tabelą dla tych samych 8 zasobów.
Oczekiwane dane: tabela (nazwa, wariant znaleziony, dysk/VDFS, wielkość liter).
