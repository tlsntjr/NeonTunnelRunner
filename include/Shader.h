#pragma once

// Vertex Shader Source
inline const char* vertexShaderSource = R"glsl(
#version 330 core
layout (location = 0) in vec3 aPos;
layout (location = 1) in vec3 aNormal;
layout (location = 2) in vec2 aTexCoord;

out vec2 TexCoord;
out vec3 FragPos;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;
uniform vec2 uCurve;

void main() {
    vec4 worldPos = model * vec4(aPos, 1.0);
    vec4 viewPos = view * worldPos;

    float dist = max(0.0, -viewPos.z);
    float curveFactor = dist * dist * 0.0006; 
    
    viewPos.x += uCurve.x * curveFactor;
    viewPos.y += uCurve.y * curveFactor;

    FragPos = vec3(worldPos);
    TexCoord = aTexCoord;
    gl_Position = projection * viewPos;
}
)glsl";

// Fragment Shader Source
inline const char* fragmentShaderSource = R"glsl(
#version 330 core
out vec4 FragColor;

in vec2 TexCoord;
in vec3 FragPos;

uniform float uTime;
uniform float uSpeed;
uniform vec2 uResolution;
uniform vec3 uCameraPos;
uniform int uObjectType;
uniform float uObstacleHue;

vec3 hsv2rgb(vec3 c) {
    vec4 K = vec4(1.0, 2.0 / 3.0, 1.0 / 3.0, 3.0);
    vec3 p = abs(fract(c.xxx + K.xyz) * 6.0 - K.www);
    return c.z * mix(K.xxx, clamp(p - K.xxx, 0.0, 1.0), c.y);
}

void main() {
    vec3 finalColor = vec3(0.0);

    if (uObjectType == 0) {
        vec2 uv = TexCoord * vec2(18.0, 100.0);
        uv.y -= uTime * (uSpeed * 0.08);

        vec2 gridUV = fract(uv) - 0.5;
        vec2 distToEdge = abs(gridUV);
        float lineDist = min(0.5 - distToEdge.x, 0.5 - distToEdge.y);

        float core = pow(clamp(1.0 - lineDist * 14.0, 0.0, 1.0), 4.0); 
        float halo = pow(clamp(1.0 - lineDist * 3.2,  0.0, 1.0), 2.2); 

        vec3 neonBase = hsv2rgb(vec3(0.6, 0.7, 0.6));

        float speedFade = clamp(1.0 - (uSpeed - 25.0) * 0.008, 0.45, 1.0);
        vec3 glowColor = (neonBase * (halo * 1.2) + vec3(0.6, 0.8, 1.0) * (core * 1.5)) * speedFade;
        vec3 bgColor = vec3(0.005, 0.005, 0.02);

        finalColor = bgColor + glowColor;

    } else if (uObjectType == 1) {
        finalColor = hsv2rgb(vec3(uObstacleHue, 0.7, 0.15));

    } else if (uObjectType == 2) {
        float pulse = 0.9 + 0.1 * sin(uTime * 5.0);
        vec3 obsHueColor = hsv2rgb(vec3(uObstacleHue, 0.85, 0.9));
        vec3 softWhiteCore = vec3(0.95, 0.9, 0.95);
        finalColor = mix(obsHueColor, softWhiteCore, 0.3) * (1.8 * pulse);

    } else if (uObjectType == 3) {
        finalColor = vec3(0.03, 0.05, 0.08);

    } else if (uObjectType == 4) {
        float pulse = 0.9 + 0.1 * sin(uTime * 8.0);
        vec3 cyanGlow = vec3(0.0, 0.9, 1.0);
        vec3 hotPinkGlow = vec3(1.0, 0.1, 0.6);
        vec3 mixedNeon = mix(cyanGlow, hotPinkGlow, 0.3);
        finalColor = mixedNeon * (2.2 * pulse);
    }

    float dist = length(FragPos - uCameraPos);
    float fog = exp(-0.011 * dist);
    finalColor = mix(vec3(0.005, 0.005, 0.015), finalColor, fog);

    finalColor = finalColor / (finalColor + vec3(1.0));
    finalColor = pow(finalColor, vec3(1.0 / 2.2));

    vec2 st = gl_FragCoord.xy / uResolution.xy;
    float vignette = st.x * st.y * (1.0 - st.x) * (1.0 - st.y);
    vignette = clamp(pow(16.0 * vignette, 0.35), 0.0, 1.0);
    finalColor *= vignette;

    FragColor = vec4(finalColor, 1.0);
}
)glsl";