# Optional Caldera view-projection update

The current casino uses a 2,500 m camera far plane outside and 250 m inside.
The two zones use separate render positions; network positions remain relative
to the zone. Normal frustum clipping is still enabled.

Use an installed Caldera SDK that recalculates projection every drawn frame and
exposes Engine::setViewFarPlane(float). Without that additive API Poker3D
uses the SDK default. The same per-frame projection change fixes held zoom
and keeps roulette picking aligned with the rendered view.

For development against the matching pre-zoom Windows preview source
(CAL-129/CAL-134 plus the preview F4 hook), the narrow
tools/caldera-view-projection.patch contains the renderer and header changes.
From the root of an isolated Caldera checkout, first run the following with
an absolute path to the patch, then apply only if the check passes:

    git apply --check <Poker3D>/tools/caldera-view-projection.patch
    git apply <Poker3D>/tools/caldera-view-projection.patch

Each Caldera module can alternatively apply only its files by running from its
own checkout with -p2 and the matching --include path, or by applying to the
combined tree before building. If the SDK already includes both features,
skip the patch. Rebuild and install to a separate prefix; configure Poker3D
with POKER3D_CALDERA_SDK pointing at that install. No SDK binaries are shipped.
