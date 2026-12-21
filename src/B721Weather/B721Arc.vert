#version 450 core
// MIT. OpenWXR v0.2 horizontal arc fallback for the B721 2048px panel.
// In SPIR-V, drivers can return -1 for the name-based attribute and
// matrix lookups. Recover the panel arc using the indexed wedge number.
// The fragment stage and the terrain samples remain OpenWXR's own.
layout(location=0) in vec3 vtx_pos;
layout(location=1) in vec2 vtx_tex0;
layout(location=0) uniform mat4 pvm;
layout(location=0) out vec2 tex_coord;
void main() {
    if(abs(pvm[3].w)>0.5 && vtx_pos.y>0.0) {
        gl_Position=pvm*vec4(vtx_pos,1.0);
        tex_coord=vtx_tex0;
    } else {
        int corner=gl_VertexID%4;
        float edge=float(gl_VertexID/4 + (corner>=2 ? 1 : 0));
        float outer=(corner==1 || corner==2) ? 1.0 : 0.0;
        float bearing=radians(edge-90.0);
        vec2 xy=vec2(266,577)+outer*351.54*vec2(sin(bearing),cos(bearing));
        gl_Position=vec4(xy/1024.0-1.0,0.0,1.0);
        tex_coord=vec2(outer,edge/180.0);
    }
}