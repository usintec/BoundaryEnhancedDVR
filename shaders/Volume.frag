#version 430 core

in vec3 TexCoord;
in vec3 WorldPos;

out vec4 FragColor;

uniform sampler3D volumeTex;

uniform vec3 cameraPos;
uniform vec3 lightPos;

const int MAX_STEPS = 256;
const float STEP_SIZE = 0.005;
//Gradient
vec3 computeGradient(vec3 pos)
{
    float h = 1.0 / 128.0;

    float xp = texture(volumeTex,pos+vec3(h,0,0)).r;
    float xm = texture(volumeTex,pos-vec3(h,0,0)).r;

    float yp = texture(volumeTex,pos+vec3(0,h,0)).r;
    float ym = texture(volumeTex,pos-vec3(0,h,0)).r;

    float zp = texture(volumeTex,pos+vec3(0,0,h)).r;
    float zm = texture(volumeTex,pos-vec3(0,0,h)).r;

    return vec3(
        xp - xm,
        yp - ym,
        zp - zm);
}
//Transfer Function
vec4 transferFunction(
    float density,
    float boundary)
{
    vec3 color =
        vec3(density);

    float opacity =
        density * 0.04 +
        boundary * 0.12;

    return vec4(
        color,
        opacity);
}
//Lighting
vec3 applyLighting(
    vec3 color,
    vec3 normal,
    vec3 lightDir,
    vec3 viewDir)
{
    float ambient = 0.2;

    float diffuse =
        max(dot(normal,lightDir),0.0);

    vec3 reflectDir =
        reflect(-lightDir,normal);

    float specular =
        pow(
            max(dot(viewDir,reflectDir),0.0),
            32.0);

    return
        color * (ambient + diffuse)
        +
        vec3(specular);
}
void main()
{
    vec3 rayDir =
        normalize(
            WorldPos -
            cameraPos);

    vec3 samplePos =
        TexCoord;

    vec4 accum =
        vec4(0.0);

    for(int i=0;i<MAX_STEPS;i++)
    {
        if(any(lessThan(samplePos,vec3(0.0))) ||
           any(greaterThan(samplePos,vec3(1.0))))
        {
            break;
        }

        float density =
            texture(
                volumeTex,
                samplePos).r;

        vec3 gradient =
            computeGradient(
                samplePos);

        float boundary =
            clamp(
                length(gradient) * 8.0,
                0.0,
                1.0);

        vec3 normal =
            length(gradient) > 0.0001
            ? normalize(gradient)
            : vec3(0.0,0.0,1.0);

        vec4 sampleColor =
            transferFunction(
                density,
                boundary);

        vec3 lightDir =
            normalize(
                lightPos -
                WorldPos);

        vec3 viewDir =
            normalize(
                cameraPos -
                WorldPos);

        sampleColor.rgb =
            applyLighting(
                sampleColor.rgb,
                normal,
                lightDir,
                viewDir);

        sampleColor.rgb +=
            boundary *
            vec3(
                1.0,
                0.3,
                0.1);

        accum.rgb +=
            (1.0 - accum.a)
            *
            sampleColor.rgb
            *
            sampleColor.a;

        accum.a +=
            (1.0 - accum.a)
            *
            sampleColor.a;

        if(accum.a > 0.98)
            break;

        samplePos +=
            rayDir *
            STEP_SIZE;
    }

    FragColor = accum;
}

