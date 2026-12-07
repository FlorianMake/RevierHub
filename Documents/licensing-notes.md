# RevierHub licensing notes

## Current direction

- Evaluate **GPLv3** for the RevierHub application source.
- Keep the code freely usable, modifiable, and redistributable under GPLv3.
- Remember that GPLv3 allows commercial use; it does not prevent someone from selling a modified fork.
- Protect the `RevierHub` name, logo, icons, and official product identity separately through trademark rights and a trademark policy.
- Require unofficial forks to use different names and branding so they cannot present themselves as the official RevierHub product.
- Preserve copyright and license notices in source and distributed versions.
- Consider Patreon, merchandise, official services, and support as the business model around the software rather than restricting use of the software itself.

## Defensive publication

- Publish important algorithms and ideas, such as heatmap or trail-processing methods, in enough detail to establish prior art.
- Include a clear author, publication date, version, pseudocode, diagrams, examples, parameters, and enough information for a competent developer to reproduce the method.
- Prefer a publicly accessible and permanently archived copy, such as a magazine publication plus a dated GitHub release or Zenodo record.
- A defensive publication can make it difficult for someone else to patent the disclosed invention, but it does not stop people from using or implementing it.
- Publication should happen before any third party files a patent application.
- Publishing may also remove the possibility of obtaining a patent personally, which is consistent with the current goal.

## Work still required

- Audit Qt modules and determine whether each is available under LGPLv3, GPLv3, or another open-source license.
- Verify the QMapLibre package and the tracked Android MapLibre plugin binary.
- Check OpenFreeMap/OpenMapTiles, MapTiler contours, Open-Meteo, fonts, icons, map data, and other bundled or remotely accessed assets.
- Add the appropriate `LICENSE`, third-party notices, attribution information, and build/source-distribution instructions before release.
- Decide whether GPLv3-only or GPLv3-or-later is appropriate after the dependency audit.
- Review the trademark and defensive-publication wording before relying on it commercially.

## Important distinction

Copyright protects the original code, documentation, and artwork. It generally does not give exclusive ownership of a feature idea such as a heatmap or trail view. GPLv3 requires preservation of license and copyright notices, but it does not guarantee prominent advertising credit on every screen.
