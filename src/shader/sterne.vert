#version 330 core
// Hintergrundsterne: nur Richtungen, die Kamera dreht sich, verschiebt sich aber nicht dagegen.
layout(location = 0) in vec3 aRichtung;
layout(location = 1) in vec4 aFarbeGroesse;   // rgb, Punktgroesse

uniform mat4 uDrehungProjektion;

out vec3 vFarbe;

void main() {
    vec4 p = uDrehungProjektion * vec4(aRichtung, 1.0);
    gl_Position = p.xyww;
    gl_PointSize = aFarbeGroesse.a;
    vFarbe = aFarbeGroesse.rgb;
}
