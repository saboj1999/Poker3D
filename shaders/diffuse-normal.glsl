// CAL-117: linear tangent-space RGB, +X along U and +Y along V.
layout(set = 2, binding = 1) uniform sampler2D normalTextureSampler;

vec3 diffuseNormalWS(vec3 N)
{
    vec3 px = dFdx(fragPosWS), py = dFdy(fragPosWS);
    vec2 ux = dFdx(fragTex), uy = dFdy(fragTex);
    if (any(isnan(px)) || any(isinf(px)) || any(isnan(py)) || any(isinf(py)) ||
        any(isnan(ux)) || any(isinf(ux)) || any(isnan(uy)) || any(isinf(uy)))
        return N;

    // Keep the SDK's exact neutral fallback on the original lighting path.
    vec3 mapped = textureGrad(normalTextureSampler, fragTex, ux, uy).rgb * 2.0 - 1.0;
    if (all(equal(mapped, vec3(0, 0, 1))) || any(isnan(mapped)) ||
        any(isinf(mapped)) || !(dot(mapped, mapped) > 1e-12))
        return N;

    // Common rescaling keeps degeneracy tests independent of UV/world units.
    vec3 p = max(abs(px), abs(py));
    float pScale = max(max(p.x, p.y), p.z);
    float uScale = max(max(abs(ux.x), abs(ux.y)), max(abs(uy.x), abs(uy.y)));
    if (!(pScale > 0.0) || !(uScale > 0.0))
        return N;
    px /= pScale;
    py /= pScale;
    vec2 sx = ux / uScale, sy = uy / uScale;
    float det = sx.x * sy.y - sx.y * sy.x;
    if (!(abs(det) > 1e-6 * length(sx) * length(sy)) ||
        !(length(cross(px, py)) > 1e-6 * length(px) * length(py)))
        return N;

    // Invert the UV Jacobian and preserve handedness on mirrored UVs.
    vec3 T = (px * sy.y - py * sx.y) * sign(det);
    vec3 Braw = (py * sx.x - px * sy.x) * sign(det);
    T -= N * dot(N, T);
    if (!(dot(T, T) > 1e-12) || !(dot(Braw, Braw) > 1e-12))
        return N;
    T = normalize(T);
    float orientation = dot(cross(N, T), normalize(Braw));
    if (!(abs(orientation) > 1e-6))
        return N;
    vec3 B = cross(N, T) * sign(orientation);
    return normalize(mat3(T, B, N) * normalize(mapped));
}
