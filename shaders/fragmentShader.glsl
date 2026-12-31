#version 330 core

#define MAX_LIGHTS 64
#define FIRST_LIGHTS 10
#define MORE_LIGHTS (MAX_LIGHTS - FIRST_LIGHTS)

// Data structs
struct myLight {
    vec4 position;
    vec4 intensity;

	float ambientCoeficient;
	float attenuationCoeficient;

	int type;

	float innerCosine;
};

struct myMaterial {
    vec4 ambientColor;
    vec4 diffuseColor;
    vec4 specularColor;

	float shininess;
	float opacity;
};

struct myTexture {
    int haveDiffuseTexture;
    int haveAmbientOclusionsTexture;
    int haveSpecularTexture;
    int haveAlphaTexture;
};

// Interpolated values from the vertex shaders
in vec3 vertexPosition_out;
in vec3 vertexNormal_out;
in vec2 vertexUV_out;

in vec3 normalizedVertexPosition_out;

// Ouput data
layout(location = 0) out vec4 FragColor;

// Buffers
layout (std140) uniform LightBuffer {
    myLight lights[FIRST_LIGHTS];
    vec4 spots[FIRST_LIGHTS]; // Direccion de cada foco y coseno de su angulo
    myLight moreLights[MORE_LIGHTS]; // El resto de las luces
    vec4 moreSpots[MORE_LIGHTS];
};

layout (std140) uniform MaterialBuffer {
    myMaterial material;
};

layout (std140) uniform TextureBuffer {
    myTexture tex;
};

// Uniforms
uniform int lightAmount;
uniform vec3 cameraPosition;

// Samplers
uniform sampler2D textureDiffuse;
uniform sampler2D textureOclusions;
uniform sampler2D textureSpecular;
uniform sampler2D textureAlpha;

// FUNCION QUE CALCULA EL MODELO DE REFLEXION DE PHONG
vec3 Phong(myLight light, vec4 spot, vec3 ambientColor, vec3 surfaceColor, vec3 specularColor) {
    vec3 Ambient;
    vec3 Diffuse;
    vec3 Specular;
    vec3 dist;
    // Realizar diferentes calculos
    if (light.type == 1) {
        // Luz direccional
        dist = -light.position.xyz;
    } else {
        // Por defecto luz puntual
	    dist = light.position.xyz - vertexPosition_out; //3D distance
    }
	
    float d = sqrt(pow(dist.x, 2) + pow(dist.y, 2) + pow(dist.z, 2)); //1D Distance

    vec3 surfaceToLight = normalize(dist);
    vec3 surfaceToCamera = normalize(cameraPosition - vertexPosition_out);

    // Interpolar entre vertices acorta la normal
    vec3 normal = normalize(vertexNormal_out);

	// COMPONENTE AMBIENTAL
    Ambient = light.intensity.rgb * ambientColor * light.ambientCoeficient;
  	
    // COMPONENTE DIFUSA
	float diffuseCoefficient = max(0.0, dot(normal, surfaceToLight));
    Diffuse = light.intensity.rgb * surfaceColor * diffuseCoefficient;

    // COMPONENTE ESPECULAR
	float specularCoefficient = 0.0;
	if (diffuseCoefficient > 0.0) {
		specularCoefficient = pow(max(0.0, dot(surfaceToCamera, reflect(-surfaceToLight, normal))), material.shininess);
	}
    Specular = light.intensity.rgb * specularColor * specularCoefficient;

	float attenuation = 1.0 / (1.0 + light.attenuationCoeficient * pow(d, 2)); //Attenuation
	if (light.type == 1) attenuation = 1.0; // Una luz direccional no tiene distancia
	if (light.type == 2) attenuation *= smoothstep(spot.w, light.innerCosine, dot(-surfaceToLight, spot.xyz)); // Foco
    return Ambient + (Diffuse + Specular) * attenuation;  
} 

void main(){
    vec4 surfaceColor;
    vec4 specularColor;
  	
    //Color difusa
    if (tex.haveDiffuseTexture == 1){
        surfaceColor = texture(textureDiffuse, vertexUV_out) * material.diffuseColor;
    } else {
        surfaceColor = material.diffuseColor;
    }

	//Color oclusiones ambientales
    if (tex.haveAmbientOclusionsTexture == 1){
        surfaceColor = surfaceColor * texture(textureOclusions, vertexUV_out);
    }
    // Solo cambia la luz ambiental
    vec3 ambientColor = surfaceColor.rgb * material.ambientColor.rgb;

	//Color especular
    if (tex.haveSpecularTexture == 1){
        specularColor = texture(textureSpecular, vertexUV_out) * material.specularColor;
    } else {
        specularColor = material.specularColor;
    }

    // Output color = addition of all the colors of the texture at the specified UV
    vec4 finalColor = vec4(0,0,0,0);
    for (int i = 0; i < lightAmount; i++){
        if (i < FIRST_LIGHTS) finalColor.rgb += Phong(lights[i], spots[i], ambientColor, surfaceColor.rgb, specularColor.rgb);
        else finalColor.rgb += Phong(moreLights[i - FIRST_LIGHTS], moreSpots[i - FIRST_LIGHTS], ambientColor, surfaceColor.rgb, specularColor.rgb);
    }

	if (tex.haveAlphaTexture == 1){
		finalColor.a = texture(textureAlpha, vertexUV_out).r; // Opaco en blanco, como map_d
	} else {
		finalColor.a = 1;
	}
	finalColor.a *= material.opacity;

    FragColor = finalColor;
}
