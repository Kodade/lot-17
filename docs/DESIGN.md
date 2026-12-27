# Lot 17 design

How the game looks, on screen and off. Version 1, December 27, 2026. For what the game does, see the [build plan](PLAN.md). For controls and tuning, see [M1](M1.md).

The title is still open in the plan. If it changes, the palette, type, icons, HUD and scene art all carry over. Only the logo, app icon and signs get redrawn.

## 1. The idea

**Old Florida jobsite.** An old Central Florida ranch on a lake, jade shutters, an orange front door, a yellow machine in the yard. Every color and shape comes from something already standing on the lot.

Three things carry the brand. Use them before inventing anything new.

| Element | Where it comes from | Where it goes |
|---|---|---|
| The lot stake | The wood lath that marks a lot before any work starts | The 1 in the logo, app icon, stakes in the yard |
| Flagging tape | The orange ribbon tied to it | Labels and section tags in the UI, the SOLD rider |
| The tape measure | The tool on every belt | Anything that fills up: bucket, load, progress |

One picture carries the promise: **same door, different view.** The shed blocks the lake on purchase day. On listing day the same doorway frames open water. Use that pair first on the title screen, in a trailer and on a store page.

## 2. Logo

| Version | Use | Files in `Art/Brand/logo/` |
|---|---|---|
| Horizontal | Title screen, website header, wide art | `lot17-horizontal-*` |
| Stacked | Posters, tall capsules, shirts | `lot17-stacked-*` |
| The 17 | Tight spots, watermark, loading spinner | `lot17-mark-*` |

Each comes in `on-dark`, `on-light`, `white` and `black`. SVG is the master. PNGs have transparent backgrounds.

- **Space:** leave one stake width clear on all sides.
- **Smallest size:** full logo 120 px wide. Under that, use the 17. At 48 px and under, use `web/favicon.svg`.
- **Leave alone:** tape stays orange and points left. No tilt, outline, shadow or recolor.
- **On art:** put the color logo on jade sky. Over a photo or screenshot use the white version on a dark area.

## 3. Color

Unreal materials and the HUD want linear values. Web and image tools want hex. Both are listed. `Art/Brand/tokens/Lot17Palette.h` has the linear values ready to include.

### Brand

| Name | Hex | Unreal linear (R, G, B) | Use |
|---|---|---|---|
| Jade Deep | `#0B3B3A` | `0.003, 0.044, 0.042` | Menu backgrounds, web background |
| Jade | `#14605B` | `0.007, 0.117, 0.105` | App icon, second buttons, sign faces |
| Stucco | `#F6F1E4` | `0.922, 0.880, 0.776` | Text on dark, light panels |
| Loader Gold | `#FFBD38` | `1.000, 0.509, 0.040` | The loader, the main button, gauges |
| Flag Orange | `#FF5A1F` | `1.000, 0.102, 0.014` | Tape, ribbons, the front door |

### Off the lot

For scenery, illustration and material tints.

| Name | Hex | Unreal linear (R, G, B) | Use |
|---|---|---|---|
| Shutter | `#3FA796` | `0.050, 0.386, 0.305` | Shutters, saved messages |
| Mist | `#CFE6DD` | `0.624, 0.791, 0.723` | Quiet text on dark |
| Iron | `#11191B` | `0.006, 0.010, 0.011` | HUD panels, text on gold |
| Iron Mid | `#2B383A` | `0.024, 0.040, 0.042` | Empty gauges, tracks |
| Slab | `#AEB8B4` | `0.423, 0.479, 0.456` | Concrete, steel |
| Gold Deep | `#C97A0A` | `0.584, 0.195, 0.003` | Shaded side of gold, button lip |
| Flag Deep | `#B93A0C` | `0.485, 0.042, 0.004` | Shaded tape, orange text on light, reset buttons |
| Pine | `#EBBB74` | `0.831, 0.497, 0.175` | Lumber |
| Pine Deep | `#B87F3C` | `0.479, 0.212, 0.045` | Shaded lumber |
| Sand | `#D29F63` | `0.644, 0.347, 0.125` | Graded yard |
| Soil | `#6B4122` | `0.147, 0.053, 0.016` | Loose fill |
| Soil Deep | `#4A2B15` | `0.069, 0.024, 0.007` | Wet or shaded fill |
| Lake | `#2C86B8` | `0.025, 0.238, 0.479` | Water |
| Lake Light | `#7CC4E4` | `0.202, 0.552, 0.776` | Glass, glints |
| Sky | `#BFE3EF` | `0.521, 0.768, 0.863` | Daylight |
| Lawn | `#6E9B3A` | `0.156, 0.328, 0.042` | Sod |
| Lawn Deep | `#3E6B2F` | `0.048, 0.147, 0.028` | Shaded sod |

### Reading text

Measured contrast. Body text needs 4.5 or better, large type 3 or better.

| Text on background | Ratio | OK for |
|---|---|---|
| Stucco on Iron, Jade Deep, Jade | 15.8, 10.9, 6.5 | Everything |
| Mist on Iron, Jade Deep, Jade | 13.6, 9.4, 5.6 | Everything |
| Loader Gold on Iron, Jade Deep | 10.7, 7.4 | Everything |
| Iron on Loader Gold, Flag Orange | 10.7, 5.7 | Everything |
| Jade Deep, Jade, Flag Deep on Stucco | 10.9, 6.5, 5.1 | Everything |
| Flag Orange on Jade Deep, Loader Gold on Jade | 4.0, 4.4 | Large type and icons |
| Loader Gold or Flag Orange on Stucco | 1.5, 2.8 | Never text |

**Gold means go.** One gold button per screen. **Orange means look here.** Tape ribbons and the current job. Neither one is decoration.

## 4. Type

All free under the SIL Open Font License. They can ship inside the game. Files and licenses are in `Art/Brand/fonts/`.

| Font file | Use | Size at 1080p |
|---|---|---|
| `Lot17-Archivo-ExpandedBlack.ttf` | Property names, screen titles, the sale price | 44 to 72 |
| `Lot17-Archivo-Bold.ttf` | Buttons, labels, prompts | 18 to 25 |
| `Lot17-Archivo-Medium.ttf` | Sentences, buyer notes, settings | 16 to 20 |
| `Lot17-Archivo-CondensedBold.ttf` | Gauges, readouts, ribbons, ledger numbers | 20 to 28 |
| `CaveatBrush-Regular.ttf` | Marker on lumber, stakes and photo captions | 28 and up |

Unreal imports TTF directly, so Archivo is cut into four fixed files. On the web load Archivo from Google Fonts with the width axis (`Archivo:wdth,wght@62..125,100..900`).

Write in sentence case. Capitals are for signs and the logo. Caveat Brush only appears where a person in the game wrote something.

## 5. In the game

Boards for all of this are on the Lot 17 Brand and Game Kit canvas. Sizes below are at 1920 x 1080. The current HUD already scales from a 1536 px width, so divide by 1.25 for values in `DrawHUD`.

### Loader HUD

Keep the middle of the screen clear. The yard and the bucket are the game.

- **Bottom left, 540 x 242:** machine name on an orange ribbon, speed, the bucket gauge, then engine load, lift and tilt.
- **Bottom right, 740 x 162:** the controls, as keys you can recognize at a glance.
- **Top left:** the current job. One line.
- **Panels:** Iron at 90%, 8 px corners, no border and no bar down the side.
- **Bucket gauge:** gold tape on Iron Mid with tick marks. Reveal the fill from the left. Never stretch it, or the ticks lie.

The gold already in `DrawHUD`, `(1, .51, .04)`, is Loader Gold. Keep it. These are the other swaps:

| In `ARanchHUD::DrawHUD` | Now | Change to |
|---|---|---|
| `Panel` | `(.007, .012, .016, .87)` | `Lot17Palette::Iron` at `.9` alpha |
| Empty bars | `(.09, .1, .11)` | `Lot17Palette::IronMid` |
| `FLinearColor::White` | Pure white | `Lot17Palette::Stucco` |
| 4 px gold side bar | On every panel | Drop it. Use `T_UI_Ribbon` behind the machine name |
| `GetMediumFont()` | Engine font | Archivo, once the fonts are imported |

### Menus and screens

- **Title menu:** the doorway fills the right side. The shed stands there until the player has sold a first flip. After that the title screen opens on the lake.
- **Offers:** two buyers, what each one wants, and the numbers. The best offer turns gold. What you keep is the biggest number on the page, because the higher sale can leave less profit.
- **Buttons:** gold for the main action, jade for the second choice, outline for walking away, Flag Deep for anything that cannot be undone. At least 60 px tall, 6 px corners, 5 px darker lip that disappears when pressed.
- **Messages:** say what happened, then what to do. "Edge of the practice yard. Reverse or steer away."

### Icons

Thirty-two icons on a 48 px grid with a 3.5 px line and square ends. White PNGs at 128 px, so set the color with the tint in UMG.

| Group | Icons |
|---|---|
| In the cab | loader, bucket, lift, tilt, engine-load, cab-view, follow-view, on-foot |
| On the job | demolish, grade, pour, post-beam, cut, nailer, paint, landscape, stage, crew |
| At the sale | listing, view, shade, lawn, dogs, buyer, offer, ledger, photo, sold |
| System | lot, save, reset, settings |

New icons follow the same grid and line. Always pair an icon with a word the first time it appears on a screen.

### Signs and decals

| Texture | Size | Put it on |
|---|---|---|
| `T_Sign_ForSale` | 2048 x 1024 | Yard sign when the lot is listed. 2:1, so 48 x 24 in reads right |
| `T_Sign_Sold` | 1024 x 256 | Rider under the sign when an offer is accepted |
| `T_Stake_Lot17` | 256 x 2048 | Front face of a lot stake |
| `T_Decal_L17` | 512 x 256 | Loader side panel. Transparent |
| `T_Decal_Hazard` | 1024 x 128 | Lift arms and bucket edge. Tiles sideways |

These are clean. Add sun fade, dust and rust in the material so one texture can look new or old.

## 6. Illustration

Flat shapes, solid color, four bands of sky. No gradients, no outlines, no drop shadows. Side on, never in perspective, except the doorway.

| Light | Use | File in `Art/Brand/key-art/` |
|---|---|---|
| Jade | Anything with the logo on it | `lakeview-jade.png` |
| Day | Guides, loading screens, purchase day | `lakeview-day.png`, `doorway-before.png` |
| Golden hour | Listing, sale, credits | `lakeview-gold.png`, `doorway-after.png` |

Keep the logo off the sun and the machine. Put real screenshots next to the illustration on any store page so nobody mistakes one for the other. The paintings in [concept](concept/) stay as targets for the 3D look.

## 7. Files

Everything below is made by scripts. Edit the script, not the PNG.

| Folder | What is in it |
|---|---|
| `Art/Brand/logo/` | Three logo versions in four colorings, SVG and PNG |
| `Art/Brand/app/` | App icon masters, 512 and 1024 PNG, `lot17.icns` |
| `Art/Brand/web/` | `favicon.ico`, `favicon.svg`, touch icon, install icons, `site.webmanifest` |
| `Art/Brand/ui/icons/` | 32 game icons, SVG and white PNG |
| `Art/Brand/ui/hud/` | Panel, key, buttons, ribbon and tape gauge textures |
| `Art/Brand/in-world/` | Signs, stake, decals, side view of the loader |
| `Art/Brand/key-art/` | Yard in three lights, doorway before and after |
| `Art/Brand/social/` | Link preview, GitHub, X header, YouTube banner, avatar |
| `Art/Brand/store/` | Steam capsules and library art, itch.io cover |
| `Art/Brand/fonts/` | Five fonts and their licenses |
| `Art/Brand/tokens/` | Palette as JSON, CSS and an Unreal header |
| `Art/Brand/source/` | The scripts that draw all of it |
| `Build/Mac/Resources/Assets.xcassets` | Mac app icon set |
| `Build/Windows/Application.ico` | Windows app icon, for later |
| `Content/Splash/Splash.png` | Startup splash, 960 x 540. Goes in through Git LFS |
| `Lot17.png` | Thumbnail in the Unreal project browser |

To rebuild after changing a color or shape, run this from `Art/Brand/source/`. It writes to a `dist` folder laid out like the repo.

```bash
brew install librsvg
pip3 install fonttools pillow
python3 build.py
```

Colors live in `lib.py`, the scene in `scene.py`, icons in `icons.py`.

## 8. Putting it in the game

1. **App icon and splash.** Copy the kit into the repo root and run `scripts/build-mac.sh`. Check the Dock and Finder. The icon path has not been tested on Studio with 5.9. If the Unreal icon still shows, compare against `Engine/Build/Mac/Resources/Assets.xcassets`. One person on the [Unreal forums](https://forums.unrealengine.com/t/how-to-change-mac-os-app-icon/2014352) reports using `Resources/Mac/` next to the project file.
2. **Fonts.** Drag the TTFs into `Content/Lot17/UI/Fonts` and make one composite font with the five faces.
3. **Icons and HUD textures.** Import to `Content/Lot17/UI`. Set compression to UserInterface2D and texture group to UI. In a UMG brush, draw `T_UI_Panel`, `T_UI_Key` and the buttons as Box with a 0.25 margin.
4. **Signs and decals.** Import to `Content/Lot17/Signs`. Leave sRGB on and mipmaps on.
5. **Palette.** Copy `Lot17Palette.h` into `Source/Lot17/` and make the swaps in section 5.
6. **Website.** Serve everything in `Art/Brand/web/` from the site root and add:

```html
<link rel="icon" href="/favicon.ico" sizes="48x48">
<link rel="icon" href="/favicon.svg" type="image/svg+xml">
<link rel="apple-touch-icon" href="/apple-touch-icon.png">
<link rel="manifest" href="/site.webmanifest">
<meta name="theme-color" content="#0B3B3A">
```

## 9. Before you call it done

- Can you read the bucket gauge from the cab without looking away from the edge?
- Is there one gold button on the screen?
- Does the 17 still read at 16 px in a browser tab?
- Turn the screenshot gray. Can you still tell the main button from the rest?
- Could this sign, stake or label turn up on a real job in Central Florida?
