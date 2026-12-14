#ifndef FOG_H
#define FOG_H

float nlRenderFogFade(float relativeDist, vec3 FOG_COLOR, vec2 FOG_CONTROL) {
  #ifdef NL_FOG
    float fade = smoothstep(FOG_CONTROL.x, FOG_CONTROL.y, relativeDist);

    // misty effect
    float density = NL_MIST_DENSITY*(19.0 - 18.0*FOG_COLOR.g);
    fade += (1.0-fade)*(0.3-0.3*exp(-relativeDist*relativeDist*density));

    return NL_FOG * fade;
  #else
    return 0.0;
  #endif
}

vec3 nlGodRayBiomeTint(vec3 biomeFogColor) {
  // Minecraft supplies a fog palette that changes with the current biome.
  // Use that palette as a smooth proxy rather than hard-coding biome IDs.
  vec3 fog = max(biomeFogColor, vec3_splat(0.001));
  float warm = clamp(3.0*(fog.r-fog.b), 0.0, 1.0);
  float green = clamp(4.0*(fog.g-max(fog.r,fog.b)), 0.0, 1.0);
  float cold = clamp(3.0*(fog.b-fog.r), 0.0, 1.0);

  return clamp(
    vec3(1.0 + 0.10*warm - 0.03*cold,
         1.0 + 0.06*green,
         1.0 + 0.12*cold + 0.03*green),
    vec3_splat(0.90), vec3_splat(1.12)
  );
}

float nlRenderGodRayIntensity(vec3 viewDir, vec3 sunDir, float t, vec2 uv1, float relativeDist, vec3 FOG_COLOR, float dayFactor) {
  // Build a screen-facing polar coordinate system around the sun direction.
  // The ray pattern spreads out from the sun rather than appearing as random noise.
  vec3 axis = normalize(sunDir);
  vec3 referenceUp = abs(axis.y) < 0.95 ? vec3(0.0, 1.0, 0.0) : vec3(1.0, 0.0, 0.0);
  vec3 right = normalize(cross(axis, referenceUp));
  vec3 up = normalize(cross(right, axis));

  vec3 rayDir = normalize(-viewDir);
  float sunFacing = dot(rayDir, axis);
  vec3 tangent = rayDir - axis*sunFacing;
  vec2 polar = vec2(dot(tangent, right), dot(tangent, up));
  float radius = length(polar);
  float angle = atan2(polar.y, polar.x);

  // Several broad, softened shafts with slight animated distortion.
  float distortion = 0.65*sin(angle*2.7 - 0.07*t) + 0.35*sin(angle*5.0 + 0.035*t);
  float beamWave = cos(angle*10.0 + radius*24.0 + distortion);
  float beams = pow(max(0.0, 0.5 + 0.5*beamWave), 5.0);
  float radialFade = 1.0 - smoothstep(0.055, 0.72, radius);
  float centerFade = smoothstep(0.012, 0.075, radius);

  // Minecraft's sky-light channel falls behind solid cover and rises near open edges.
  // This gives a soft shadow boundary around walls without a depth-texture pass.
  float skyExposure = smoothstep(0.10, 0.70, uv1.y);
  float distanceFade = mix(0.30, 1.0, smoothstep(0.015, 0.52, relativeDist));
  float sunAboveHorizon = smoothstep(-0.10, 0.16, dayFactor);
  float facingFade = smoothstep(-0.04, 0.24, sunFacing);

  // Biome fog colors subtly change shaft strength to avoid one fixed tint everywhere.
  float warmth = clamp(3.0*(FOG_COLOR.r-FOG_COLOR.b), 0.0, 1.0);
  float greenery = clamp(4.0*(FOG_COLOR.g-max(FOG_COLOR.r,FOG_COLOR.b)), 0.0, 1.0);
  float coolness = clamp(3.0*(FOG_COLOR.b-FOG_COLOR.r), 0.0, 1.0);
  float biomeFactor = clamp(0.90 + 0.08*warmth + 0.06*greenery + 0.08*coolness, 0.82, 1.10);

  return clamp(beams*radialFade*centerFade*skyExposure*distanceFade*sunAboveHorizon*facingFade*biomeFactor, 0.0, 1.0);
}

#endif
