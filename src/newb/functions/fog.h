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

float nlRenderGodRayIntensity(vec3 cPos, vec3 worldPos, float t, vec2 uv1, float relativeDist, vec3 FOG_COLOR, float dayFactor) {
  // Offset wPos (only works upto 16 blocks).
  vec3 offset = cPos - 16.0*fract(worldPos*0.0625);
  offset = abs(2.0*fract(offset*0.0625)-1.0);
  offset = offset*offset*(3.0-2.0*offset);

  vec3 nrmof = normalize(worldPos);
  float u = nrmof.z/length(nrmof.zy);
  float diff = dot(offset,vec3(0.1,0.2,1.0)) + 0.07*t;
  float mask = nrmof.x*nrmof.x;

  float vol = sin(7.0*u + 1.5*diff)*sin(3.0*u + diff);
  vol *= vol*mask*(1.0-mask*mask);

  // Sky light fades the effect when the player or a block is sheltered.
  float skyExposure = smoothstep(0.18, 0.92, uv1.y);
  vol *= skyExposure*skyExposure;

  vol *= relativeDist*relativeDist;

  // Only direct sunlight: no fake solar shafts during the night.
  float sunAboveHorizon = smoothstep(-0.08, 0.12, dayFactor);
  float sunAngle = 0.55 + 0.45*(1.0-clamp(dayFactor, 0.0, 1.0));
  vol *= sunAboveHorizon*sunAngle;

  // Let the current biome fog palette subtly affect ray intensity.
  float warmth = clamp(3.0*(FOG_COLOR.r-FOG_COLOR.b), 0.0, 1.0);
  float greenery = clamp(4.0*(FOG_COLOR.g-max(FOG_COLOR.r,FOG_COLOR.b)), 0.0, 1.0);
  float coolness = clamp(3.0*(FOG_COLOR.b-FOG_COLOR.r), 0.0, 1.0);
  float biomeFactor = clamp(0.84 + 0.12*warmth + 0.10*greenery + 0.12*coolness, 0.80, 1.12);
  vol *= biomeFactor;

  // Softer transition avoids a harsh, over-bright band.
  return smoothstep(0.0, 0.24, vol);
}

#endif
