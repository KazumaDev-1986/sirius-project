#version 330
in vec3 fragNormal;
in vec4 fragColor;

out vec4 finalColor;

void main() {
    vec3 lightDir = normalize(vec3(0.5, 1.0, 0.3));
    vec3 normal = normalize(fragNormal);

    float diff = max(dot(normal, lightDir), 0.15);

    // Multiplicas tu color de vértice por la intensidad de la luz
    finalColor = vec4(fragColor.rgb * diff, fragColor.a);
}
