#version 450 core
// MIT. B721 panel only. Preserve the measured polar texture and its alpha.
// Keep returns off neighboring panel instruments. The display is 512 px wide.
layout(location=0) in vec2 tex_coord;
layout(location=0) out vec4 pixel;
layout(location=10,binding=0) uniform sampler2D tex;
layout(location=12) uniform float brt;
void main() {
    if(gl_FragCoord.x<10.0 || gl_FragCoord.x>=522.0) discard;
    vec4 echo=texture(tex,tex_coord);
    // Unresolved named uniforms default to zero on the tested Zink driver.
    // Use a moderate intensity in that case. No return stays transparent.
    float intensity=brt>0.0 ? clamp(brt,0.0,1.0) : 0.80;
    pixel=vec4(echo.rgb*intensity,echo.a);
}