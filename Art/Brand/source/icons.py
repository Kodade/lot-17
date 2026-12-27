"""Game icon set. 48x48 grid, 3.5 stroke, square cut ends. One color (currentColor) so UMG and CSS can tint them."""
S = 'fill="none" stroke="currentColor" stroke-width="3.5" stroke-linejoin="miter" stroke-miterlimit="8"'
F = 'fill="currentColor"'
p = lambda d: f'<path {S} d="{d}"/>'
f = lambda d: f'<path {F} d="{d}"/>'
c = lambda x, y, r: f'<circle {S} cx="{x}" cy="{y}" r="{r}"/>'
d = lambda x, y, r: f'<circle {F} cx="{x}" cy="{y}" r="{r}"/>'

ICONS = {
  # In the cab
  "loader": '<path fill="currentColor" fill-rule="evenodd" d="M5 21H15V8H29L32 21V31H5ZM18.5 11.5V15.5H27.5L26.5 11.5Z"/>' + p("M8 17H13L31 19.5L39 31") + f("M37 26L39 36H42L48 32V28L42 32Z") + p("M9 41H28A4 4 0 0 0 28 34.5H9A3.25 3.25 0 0 0 9 41Z"),
  "bucket": p("M8 10L13 34Q14 38 18 37L42 24L40 20H16") + d(9, 10, 3.5) + f("M20 17Q22 9 28 11Q33 6 38 17Z"),
  "lift": p("M6 40H22M8 34L30 24L40 32") + f("M37 29L39 40H42L47 36V33L42 36Z") + p("M18 20V6M11.5 13L18 6L24.5 13"),
  "tilt": p("M6 26L10 40Q11 42 14 41L32 33L30 29H12") + p("M20 16A15 15 0 0 1 41 28M41.5 18V28.5H31"),
  "engine-load": p("M6 36A19 19 0 1 1 42 36") + p("M24 32L34 18") + d(24, 32, 4) + p("M6 24H11M24 11V16M42 24H37"),
  "cab-view": p("M8 42L14 8H34L40 42") + p("M12 20H36") + p("M14 42V34H34V42") + d(24, 28, 2.5),
  "follow-view": p("M5 14H30V34H5ZM30 21L43 14V34L30 27") + d(12, 21, 2.5),
  "on-foot": p("M14 6H26V22L38 29Q42 31 42 36V38H14Z") + p("M10 43.5H43") + p("M26 14H20M26 21H20"),
  "save": p("M7 7H34L41 14V41H7Z") + p("M14 7V17H30V7") + p("M14 41V27H34V41"),
  "reset": p("M39 24A15 15 0 1 1 33 12M34 4V13.5H24"),
  # Doing the work
  "demolish": p("M8 41V24L20 14L26 19L23 26L30 30L27 41Z") + p("M33 8L38 13M42 20L46 18M29 6L28 2.5") + p("M36 41H44V35L38 31"),
  "grade": p("M4 40H44") + f("M26 34L29 18H33L31 30L44 34Z") + p("M31 20L42 10") + p("M20 24H6M12 17.5L5.5 24L12 30.5"),
  "pour": p("M6 8H30L24 24H14Z") + f("M17 26H22V32H17Z") + p("M6 36H42V42H6Z") + p("M30 8H36V14"),
  "post-beam": p("M10 42V19M38 42V19M5 19H43") + p("M7 19L24 7L41 19") + p("M10 28L18 19.5M38 28L30 19.5"),
  "cut": c(28, 21, 11) + d(28, 21, 3) + p("M5 35H43") + p("M17 21H8V10H20") + p("M12 40V43M20 40V43M28 40V43M36 40V43"),
  "nailer": p("M8 9H34V20H22L17 38H8L12 20H8Z") + p("M34 14.5H40M22 26H27V20") + p("M40 9V20") + p("M42 30V42M39 30H45"),
  "paint": p("M8 8H36V19H8Z") + p("M36 13H42V26H25V32") + f("M22 31H28V44H22Z"),
  "landscape": p("M24 43V22M14 43H34") + p("M24 22Q16 10 6 18M24 22Q32 10 42 18M24 22Q12 20 8 31M24 22Q36 20 40 31M24 22V6"),
  "stage": p("M12 26V12H36V26") + p("M6 22H12V31H36V22H42V37H6Z") + p("M11 37V43M37 37V43"),
  "crew": p("M7 31A17 17 0 0 1 41 31") + p("M3 33H45V39H3Z") + p("M19 15V25M29 15V25"),
  # Making the sale
  "view": p("M8 43V6H40V43") + p("M4 43H44") + c(24, 20, 5) + p("M13 30H35M17 36H31"),
  "shade": p("M5 23L24 10L43 23") + p("M11 21V42M37 21V42") + p("M17 34H31M17 41H31") + p("M36 4V8M43 7L40 10.5M29 7L31 10"),
  "lawn": p("M4 42H44") + p("M10 42Q10 28 5 22M16 42Q15 24 20 14M24 42V28M31 42Q32 22 28 10M38 42Q38 30 43 24"),
  "dogs": f("M24 24C31 24 37 32 37 37C37 43 30 42 24 40C18 42 11 43 11 37C11 32 17 24 24 24Z") + ''.join(f'<ellipse {F} cx="{x}" cy="{y}" rx="3.8" ry="5.4" transform="rotate({a} {x} {y})"/>' for x, y, a in ((8, 23, -28), (17, 13, -10), (31, 13, 10), (40, 23, 28))),
  "buyer": c(24, 14, 8) + p("M8 43V38Q8 28 18 28H30Q40 28 40 38V43"),
  "offer": p("M6 6H25L43 24L25 42L6 23Z") + d(15, 15, 3.5) + p("M21 27L29 19M26 32L34 24"),
  "ledger": p("M8 6H40V42H8Z") + p("M15 15H33M15 23H33M15 31H23") + p("M28 33L31 36L36 28"),
  "photo": p("M5 13H14L17 7H31L34 13H43V40H5Z") + c(24, 26, 8),
  "listing": p("M8 44V6H42") + p("M15 13H42V31H15Z") + p("M21 6V13M36 6V13") + p("M21 22H36"),
  "lot": p("M19 5H29V35L24 44L19 35Z") + f("M31 11V20H19L6 25L9 19L4 15L18 11Z") ,
  "sold": p("M7 24L18 35L41 10") + p("M7 43H41"),
  "settings": p("M6 14H27M37 14H42M6 34H11M21 34H42") + c(32, 14, 5) + c(16, 34, 5),
}
GROUPS = {"In the cab": ["loader", "bucket", "lift", "tilt", "engine-load", "cab-view", "follow-view", "on-foot"],
          "On the job": ["demolish", "grade", "pour", "post-beam", "cut", "nailer", "paint", "landscape", "stage", "crew"],
          "At the sale": ["listing", "view", "shade", "lawn", "dogs", "buyer", "offer", "ledger", "photo", "sold"],
          "System": ["lot", "save", "reset", "settings"]}
assert sorted(sum(GROUPS.values(), [])) == sorted(ICONS)


def icon_svg(name, color="currentColor", size=48):
    return (f'<svg xmlns="http://www.w3.org/2000/svg" width="{size}" height="{size}" viewBox="0 0 48 48">'
            + ICONS[name].replace("currentColor", color) + "</svg>\n")
