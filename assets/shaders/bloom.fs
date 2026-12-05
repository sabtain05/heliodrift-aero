#version 100
precision mediump float;

varying vec2 fragTexCoord;
varying vec4 fragColor;

uniform sampler2D texture0;
uniform vec2 uResolution;
uniform float uBoost;
uniform float uFlash;

void main() {
    vec2 px = 1.6 / max(uResolution, vec2(1.0));
    vec4 center = texture2D(texture0, fragTexCoord);

    vec3 glow = vec3(0.0);
    glow += texture2D(texture0, fragTexCoord + vec2(px.x, 0.0)).rgb;
    glow += texture2D(texture0, fragTexCoord - vec2(px.x, 0.0)).rgb;
    glow += texture2D(texture0, fragTexCoord + vec2(0.0, px.y)).rgb;
    glow += texture2D(texture0, fragTexCoord - vec2(0.0, px.y)).rgb;
    glow *= 0.25;

    float lum = dot(glow, vec3(0.299, 0.587, 0.114));
    vec3 bloom = max(glow - vec3(0.76), vec3(0.0)) * (0.45 + uBoost * 0.35) * step(0.76, lum);

    vec2 uv = fragTexCoord - 0.5;
    float edge = dot(uv, uv);
    vec3 flashTint = vec3(0.96, 0.62, 0.04) * uFlash * (0.14 + edge * 0.45);

    gl_FragColor = vec4(center.rgb + bloom + flashTint, center.a);
}