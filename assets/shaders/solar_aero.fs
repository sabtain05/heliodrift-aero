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
    float rim = pow(1.0 - max(dot(n, v), 0.0), 2.6) * 0.28;
    vec3 sunlit = base.rgb * (0.64 + diff * 0.44) + vec3(1.0, 0.96, 0.88) * rim;

    float dist = length(uCameraPos - fragPosition);
    float fogFactor = clamp((dist - 55.0) / 185.0, 0.0, 1.0);
    vec3 finalCol = mix(sunlit, uFogColor, fogFactor * fogFactor);

    gl_FragColor = vec4(finalCol, base.a);
}