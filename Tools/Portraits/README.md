# Portraits

Every face is a formula: a small Python class says what somebody looks like, and the same class always gives the same picture. Nothing here uses AI or anyone's artwork.

| File | What |
|---|---|
| `head_model.py` | Face, ears, hair and their painting. From the owner's Traveler project, Apache License 2.0 (`LICENSE.txt`), changed: see its first lines |
| `bust.py` | Shoulders, robe, collar, apron, charm |
| `kanae.py` | Arai Kanae |
| `person.py` | What the others share: skulls, a face painted from a few numbers, pieces of hairstyles |
| `company.py` | Gorou, Nagi, Itsuki, Fumi and Haruka |
| `joined.py` | The eight who join later, and Chancellor Uzen |
| `foes.py` | A face for each kind of foe |
| `render.py` | Blender: flat light and shade, dark outlines |
| `figure.py` | A whole person from the same class: body, sleeves, hands, weapon, horse |
| `figure_blender.py` | Blender: thins them out and writes the `.fig` the game reads |

`Scripts\MakePortraits.ps1` makes them all and puts them in `Content\Data\Portraits`. `Scripts\MakeFigures.ps1` does the same for the people on the board, in `Content\Data\Figures`. It needs Python with numpy and OpenCV, and Blender 5. The game itself needs neither.
