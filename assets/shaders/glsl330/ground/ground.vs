#version 330 core

// raylib fills these by name
in vec3 vertexPosition;
in vec2 vertexTexCoord;
in vec3 vertexNormal;

uniform mat4 matModel;
uniform vec3 viewPos; // camera position in world space

uniform mat4 mvp;

uniform mat4 lightVP;

out vec2 fragTexCoord;
out vec2 fragWorldXZ;
out vec4 fragLightPos;
out vec3 fragView;

out vec3 groundNormal;

void main() {
  vec4 worldPos = matModel * vec4(vertexPosition, 1.0);
  fragTexCoord  = vertexTexCoord;
  gl_Position   = mvp * vec4(vertexPosition, 1.0);  // mvp already holds matModel
  fragWorldXZ   = worldPos.xz;
  groundNormal = vertexNormal;
  fragLightPos = lightVP * worldPos;
  fragView = viewPos - worldPos.xyz;
}
