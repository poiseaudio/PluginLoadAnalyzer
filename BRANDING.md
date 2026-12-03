# Poise Audio — brand reference

Eric's established identity must be reused across Poise Audio products.
Do not replace the mark or approximate the palette from a verbal description.

## Logo

The mark consists of three separate elements: a level horizontal bar,
a small solid square to its right, and a restrained wave underneath.
It is monochrome: text color on the chosen surface. It is never the cyan
continuous waveform and outlined square introduced in Analyzer 1.2.0.

Authoritative geometry: DCC-I 2.0.2, Source/PluginEditor.cpp, reused by
Source/Branding.h and Assets/Poise-Mark.svg in this package:

- Bar: x=32, y=28, width=45, height=3.
- Solid square: x=82, y=28, width=3, height=3.
- Wave: M 33 44 C 49 30, 63 57, 84 44; stroke width 2.8.
- Preserve the original proportions, separation and stroke thickness when scaling.

## Shared palette

| Role | Exact color |
| --- | --- |
| Graphite | #10151A |
| Slate | #171E25 |
| White | #FFFFFF |
| Cool white | #F5F9FC |
| Cyan accent | #21B5EF |

Source/PoiseTheme.h reuses DCC-I's complete Dark, Bright and Gold theme values,
including borders, surfaces, text roles and meter colors. Bright is the default,
as in the supplied DCC-I 2.0.2 source. Users may select Dark or Gold in the header.
Use cyan sparingly for interaction and readings, rather than recoloring the brand mark.

## Typography

Regular-weight type, spaced capitals, restrained industrial/technical presentation.
macOS: Helvetica Neue. Windows: Segoe UI. Linux fallback: DejaVu Sans.
Product wordmarks use +0.10 tracking; control labels use normal spacing.
Avoid replacing this with the bold monospace lettering used in Analyzer 1.2.0.

## App icon and delivery preferences

For Plugin Load Analyzer, Eric requested a plain plug as the application icon.
Do not place the Poise logo, lettering or another brand mark on the plug.
The plug is an app symbol; the established Poise mark stays intact in the header.
Both Windows and macOS versions should be delivered in one combined package,
along with the open-source files. Keep downloads compact when practical.
Plugin Load Analyzer's resource indicators use green, green-yellow, yellow,
orange and red in all themes, with readable darker text variants on Bright.
These status colors supplement the shared identity; they do not recolor the mark.
Install the application for all users and include removal commands for both systems.

## References

- DCC-I-2.0.2-SourceKit copy 2: Source/ConsoleTheme.h and Source/PluginEditor.cpp.
- Poise-Audio-UI-Mood-Board.png: shared palette, type, and monochrome logo arrangement.
- Eric's correction to Plugin Load Analyzer branding, 3 December 2026.
