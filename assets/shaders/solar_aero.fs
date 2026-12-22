#version 100
precision mediump float;

varying vec2 fragTexCoord;
varying vec4 fragColor;
varying vec3 fragPosition;
varying vec3 fragNormal;

uniform sampler2D texture0;
uniform vec4 colDiffuse;
uniform vec3 uSunDir;
uniform vec3 uCameraPos;
uniform vec3 uFogColor;
uniform float uTime;

void main() {
    vec4 base = texture2D(texture0, fragTexCoord) * colDiffuse * fragColor;
    vec3 n = length(fragNormal) > 0.001 ? normalize(fragNormal) : vec3(0.0, 1.0, 0.0);
    vec3 l = normalize(uSunDir);
    vec3 v = normalize(uCameraPos - fragPosition);

    float diff = max(dot(n, l), 0.0);
    float rim = pow(1.0 - max(dot(n, v), 0.0), 3.0) * 0.35;
    vec3 sunTint = vec3(1.0, 0.82, 0.58);
    vec3 lit = base.rgb * (0.48 + diff * 0.62 * sunTint) + sunTint * rim;

    float dist = length(uCameraPos - fragPosition);
    float fogFactor = clamp((dist - 120.0) / 380.0, 0.0, 1.0);
    vec3 finalCol = mix(lit, uFogColor, fogFactor * fogFactor);

    gl_FragColor = vec4(finalCol, base.a);
}