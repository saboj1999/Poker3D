#version 450
#ifdef POKER3D_FELT_NORMAL
#extension GL_GOOGLE_include_directive : require
#endif

#define MAX_LIGHTS 100
#define MAX_SHADOW_MAPS 2

#if MAX_SHADOW_MAPS != 2
#error Update the constant shadow descriptor slot selection for this map count
#endif

layout(location = 0) in vec3 fragCol;
layout(location = 1) in vec2 fragTex;
layout(location = 2) in vec3 fragPosWS;
layout(location = 3) in vec3 fragNormWS;
layout(location = 4) in vec3 fragCamWS;

/*
 * Must match basic.vert.
 */
layout(location = 5) flat in uint fragTextureId;


struct Light
{
    /*
     * xyz = position
     *
     * w:
     *   0 = directional
     *   1 = point
     *   2 = spot
     */
    vec4 pos_type;

    /*
     * xyz = direction
     * w   = range
     */
    vec4 dir_range;

    /*
     * rgb = color
     * a   = intensity
     */
    vec4 color_intensity;

    /*
     * x = innerConeCos
     * y = outerConeCos
     * z = shadowIndex
     * w = flags
     */
    vec4 spot_shadow_flags;

    /*
     * Light-space view-projection matrix.
     */
    mat4 lightVP;
};


struct LightHeaders
{
    uint lightCount;
    float ambient;

    uint normalDebug;
    uint _pad1;
};


layout(std430, set = 1, binding = 0) readonly buffer LightBuffer
{
    LightHeaders headers;

    Light lights[
        MAX_LIGHTS
    ];
} lightBuf;


/*
 * Normal object texture.
 */
layout(set = 2, binding = 0)
uniform sampler2D textureSampler;
#ifdef CALDERA_EMISSIVE_MATERIALS
// Caldera material set 2: diffuse=0, normal=1, emissive=2.
// A missing emissive texture binds white; a zero factor emits no light.
layout(set = 2, binding = 2) uniform sampler2D emissiveTextureSampler;
layout(push_constant) uniform MaterialPush
{
    layout(offset = 16) vec4 baseColorSpecular;
    vec4 emission;
} materialPC;

vec3 linearToDisplay(vec3 rgb)
{
    rgb = max(rgb, vec3(0.0));
    return mix(1.055 * pow(rgb, vec3(1.0 / 2.4)) - 0.055,
               12.92 * rgb, lessThanEqual(rgb, vec3(0.0031308)));
}
#endif
#ifdef POKER3D_FELT_NORMAL
#include "diffuse-normal.glsl"
#endif


/*
 * Shadow map array.
 */
layout(set = 3, binding = 0)
uniform texture2D shadowMaps[MAX_SHADOW_MAPS];
layout(set = 3, binding = 1)
uniform samplerShadow shadowSampler;


layout(location = 0) out vec4 outColor;


void main()
{
#ifdef POKER3D_FELT_NORMAL
    // Compute derivatives before the self-lit lens can return.
    vec3 diffuseN = diffuseNormalWS(normalize(fragNormWS));
#else
    vec3 diffuseN = normalize(fragNormWS);
#endif
    #ifdef POKER3D_FELT_NORMAL
    if (lightBuf.headers.normalDebug == 1u) {
        outColor = vec4(diffuseN * 0.5 + 0.5, 1.0);
        return;
    }
#endif
    // Deliberately unlit textured canvas. Other room meshes and lights are unchanged.
    if (all(lessThan(fragCol, vec3(-0.5))) && fragTextureId != 0xFFFFFFFFu) {
        outColor = vec4(texture(textureSampler, fragTex).rgb, 1.0);
        return;
    }

    if (any(greaterThan(fragCol, vec3(1.1)))) {
        outColor = vec4(vec3(1.0) - exp(-1.5 * fragCol), 1.0);
        return;
    }
    const uint INVALID_ID =
        0xFFFFFFFFu;

    /*
     * ---------------------------------------------------------
     * Surface color
     * ---------------------------------------------------------
     */

    vec3 albedo = fragCol;
    // Poker3D's opaque preview textures can pack a specular mask in alpha.
    // RGB-only textures load with alpha 1; output remains opaque.
    float specularMask = 1.0;
    if (fragTextureId != INVALID_ID)
    {
        vec4 surface = texture(textureSampler, fragTex);
        albedo = surface.rgb;
        specularMask = surface.a;
    }


    #ifdef CALDERA_EMISSIVE_MATERIALS
    albedo *= materialPC.baseColorSpecular.rgb;
    specularMask *= materialPC.baseColorSpecular.a;
    #endif

    /*
     * ---------------------------------------------------------
     * Surface vectors
     * ---------------------------------------------------------
     */

    vec3 N =
        normalize(
            fragNormWS
        );

    vec3 V =
        normalize(
            fragCamWS -
            fragPosWS
        );


    /*
     * ---------------------------------------------------------
     * Material constants
     *
     * Temporary until Caldera has real materials.
     * ---------------------------------------------------------
     */

    float specularStrength = 0.5 * specularMask;

    float shininess =
        32.0;


    /*
     * Ambient is intentionally never shadowed.
     */
    vec3 color =
        albedo *
        lightBuf.headers.ambient;


    uint count =
        min(
            lightBuf.headers.lightCount,
            uint(MAX_LIGHTS)
        );


    /*
     * ---------------------------------------------------------
     * Lights
     * ---------------------------------------------------------
     */

    for (
        uint i = 0u;
        i < count;
        ++i
    )
    {
        Light Lgt =
            lightBuf.lights[i];

        uint type =
            uint(
                Lgt.pos_type.w +
                0.5
            );


        vec3 L =
            vec3(0.0);

        float attenuation =
            1.0;


        /*
         * -----------------------------------------------------
         * Directional light
         * -----------------------------------------------------
         *
         * dir_range.xyz represents the direction that light rays
         * travel:
         *
         *     light -> scene
         *
         * Lighting needs:
         *
         *     surface -> light
         *
         * so negate it.
         */

        if (
            type == 0u
        )
        {
            L =
                normalize(
                    -Lgt.dir_range.xyz
                );
        }


        /*
         * -----------------------------------------------------
         * Point light
         * -----------------------------------------------------
         */

        else if (
            type == 1u
        )
        {
            vec3 toLight =
                Lgt.pos_type.xyz -
                fragPosWS;

            float distanceToLight =
                length(
                    toLight
                );

            L =
                toLight /
                max(
                    distanceToLight,
                    1e-4
                );

            float range =
                max(
                    Lgt.dir_range.w,
                    1e-4
                );

            float falloff =
                clamp(
                    1.0 -
                    (
                        distanceToLight /
                        range
                    ),
                    0.0,
                    1.0
                );

            attenuation =
                falloff *
                falloff;
        }


        /*
         * -----------------------------------------------------
         * Spot light: radial falloff followed by a smooth cone.
         * -----------------------------------------------------
         */

        else
        {
            vec3 toLight =
                Lgt.pos_type.xyz -
                fragPosWS;

            float distanceToLight =
                length(
                    toLight
                );

            L =
                toLight /
                max(
                    distanceToLight,
                    1e-4
                );

            float range =
                max(
                    Lgt.dir_range.w,
                    1e-4
                );

            float falloff =
                clamp(
                    1.0 -
                    (
                        distanceToLight /
                        range
                    ),
                    0.0,
                    1.0
                );

            attenuation =
                falloff *
                falloff;
        }


        // The spot cutoff is independent of the shadow map. Outside the
        // cone the emitter contributes nothing, even if no map was allocated.
        if (type == 2u)
        {
            float coneCos = dot(-L, normalize(Lgt.dir_range.xyz));
            float innerCos = Lgt.spot_shadow_flags.x;
            float outerCos = Lgt.spot_shadow_flags.y;
            if (innerCos <= outerCos || coneCos <= outerCos) continue;
            attenuation *= smoothstep(outerCos, innerCos, coneCos);
        }

        /*
         * -----------------------------------------------------
         * Diffuse
         * -----------------------------------------------------
         */

        float NdotL =
            max(
                dot(
                    N,
                    L
                ),
                0.0
            );


        /*
         * -----------------------------------------------------
         * Specular
         *
         * Blinn-Phong.
         * -----------------------------------------------------
         */

        vec3 H =
            normalize(
                L +
                V
            );

        float specPow =
            0.0;

        if (
            NdotL > 0.0
        )
        {
            specPow =
                pow(
                    max(
                        dot(
                            N,
                            H
                        ),
                        0.0
                    ),
                    shininess
                );
        }


        vec3 lightColor =
            Lgt.color_intensity.rgb *
            Lgt.color_intensity.a;


        /*
         * -----------------------------------------------------
         * Shadow
         * -----------------------------------------------------
         */

        float shadowTerm =
            1.0;

        float shadowIndexF =
            Lgt.spot_shadow_flags.z;


        if (
            shadowIndexF >=
            0.0
        )
        {
            uint shadowIdx =
                uint(
                    clamp(
                        shadowIndexF,
                        0.0,
                        float(
                            MAX_SHADOW_MAPS -
                            1
                        )
                    ) +
                    0.5
                );


            /*
             * Transform this world-space fragment into the
             * shadow camera's clip space.
             */
            vec4 clip =
                Lgt.lightVP *
                vec4(
                    fragPosWS,
                    1.0
                );


            /*
             * If outside / behind the shadow camera, simply
             * treat the fragment as lit.
             */
            if (
                clip.w > 0.0 &&
                abs(clip.w) >
                1e-6
            )
            {
                vec3 ndc =
                    clip.xyz /
                    clip.w;


                /*
                 * X/Y:
                 *
                 * [-1,+1] -> [0,1]
                 */
                vec2 uv =
                    ndc.xy *
                    0.5 +
                    0.5;


                /*
                 * Vulkan depth should already be ZERO_TO_ONE.
                 *
                 * Don't clamp this.
                 *
                 * If it's outside [0,1], the fragment isn't inside
                 * this light's shadow volume.
                 */
                float zref =
                    ndc.z;


                bool insideShadowMap =
                    uv.x >= 0.0 &&
                    uv.x <= 1.0 &&

                    uv.y >= 0.0 &&
                    uv.y <= 1.0 &&

                    zref >= 0.0 &&
                    zref <= 1.0;


                if (
                    insideShadowMap
                )
                {
                    /*
                     * Slope-sensitive shadow bias.
                     *
                     * Surfaces nearly perpendicular to the light
                     * direction need little bias.
                     *
                     * Grazing-angle surfaces need more.
                     *
                     * This should behave better on curved chess
                     * pieces than one constant bias.
                     */
                    float bias =
                        max(
                            0.005 *
                            (
                                1.0 -
                                NdotL
                            ),
                            0.0005
                        );


                    /*
                     * sampler2DShadow automatically compares:
                     *
                     *     zref - bias
                     *
                     * against the stored shadow-map depth.
                     */
                    vec3 shadowCoord = vec3(uv, zref - bias);
                    // These are separate sampled-image descriptors, not texture
                    // array layers. Constant slots avoid an optional Vulkan
                    // dynamic descriptor array indexing feature.
                    if (shadowIdx == 0u)
                    {
                        shadowTerm = texture(
                            sampler2DShadow(shadowMaps[0], shadowSampler),
                            shadowCoord
                        );
                    }
                    else
                    {
                        shadowTerm = texture(
                            sampler2DShadow(shadowMaps[1], shadowSampler),
                            shadowCoord
                        );
                    }
                }
            }
        }


        /*
         * -----------------------------------------------------
         * Final direct lighting
         * -----------------------------------------------------
         */

        vec3 diffuse =
#ifdef POKER3D_FELT_NORMAL
            max(dot(diffuseN, L), 0.0) *
#else
            NdotL *
#endif
            albedo *
            lightColor;


        vec3 specular =
            specularStrength *
            specPow *
            lightColor;


        /*
         * Shadow affects direct lighting only.
         *
         * Ambient was already added before the loop.
         */
        color +=
            attenuation *
            shadowTerm *
            (
                diffuse +
                specular
            );
    }


#ifdef CALDERA_EMISSIVE_MATERIALS
    color += texture(emissiveTextureSampler, fragTex).rgb * materialPC.emission.rgb;
    if (materialPC.emission.a > 0.5) color = linearToDisplay(color);
#endif
    outColor =
        vec4(
            color,
            1.0
        );
}
