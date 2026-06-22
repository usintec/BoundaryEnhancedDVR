#version 430 core

in vec3 TexCoord;
in vec3 WorldPos;

out vec4 FragColor;

uniform sampler3D volumeTex;
uniform sampler3D flairTex;
uniform sampler2D backfaceTex;
uniform vec2 screenSize;

uniform vec3 cameraPos;
uniform vec3 lightPos;

uniform bool useBoundary;
uniform bool useFlair;
uniform bool useIllumination;

const int MAX_STEPS=256;
const float STEP_SIZE=.008;
uniform sampler3D labelTex;

float semanticOpacity(float label)
{
    if(label<.5)return .08;
    if(label<1.5)return .35;
    if(label<2.5)return .25;
    return .08;
}

vec3 semanticColor(float label)
{
    if(label<.5)return vec3(.75,.75,.75);
    if(label<1.5)return vec3(1.,0.,0.);
    if(label<2.5)return vec3(1.,.65,0.);
    return vec3(0.,.55,1.);
}

// Gradient in texture space
vec3 computeGradient(vec3 pos)
{
    vec3 h =
    vec3(
        1.0/240.0,
        1.0/240.0,
        1.0/155.0);

    float xp =
        texture(
            volumeTex,
            pos + vec3(h.x,0,0)).r;

    float xm =
        texture(
            volumeTex,
            pos - vec3(h.x,0,0)).r;

    float yp =
        texture(
            volumeTex,
            pos + vec3(0,h.y,0)).r;

    float ym =
        texture(
            volumeTex,
            pos - vec3(0,h.y,0)).r;
    
    float zp =
        texture(
            volumeTex,
            pos + vec3(0,0,h.z)).r;

    float zm =
        texture(
            volumeTex,
            pos - vec3(0,0,h.z)).r;
    return vec3(xp-xm,yp-ym,zp-zm);
}
float computeBoundaryStrength(
    vec3 gradient)
{
    float g =
        length(gradient);

    //----------------------------------
    // Normalize
    //----------------------------------

    g =
        clamp(
            g * 4.0,
            0.0,
            1.0);

    //----------------------------------
    // Nonlinear amplification
    //----------------------------------

    float gamma = 2.5;

    return pow(
        g,
        gamma);
}
vec4 transferFunction(float density,float flair,float label,float boundary)
{
    vec3 color=semanticColor(label);
    float opacity=density*semanticOpacity(label);
    opacity += boundary * 0.18;
    opacity += flair * 0.10;
    opacity=clamp(opacity,0.,1.);

    return vec4(color,opacity);
}
vec3 applyPhongLighting(
    vec3 baseColor,
    vec3 normal,
    vec3 lightDir,
    vec3 viewDir)
{
    //--------------------------------
    // Ambient
    //--------------------------------

    float ambient =
        0.25;

    //--------------------------------
    // Diffuse
    //--------------------------------

    float diffuse =
        max(
            dot(
                normal,
                lightDir),
            0.0);

    //--------------------------------
    // Specular
    //--------------------------------

    vec3 reflectDir =
        reflect(
            -lightDir,
            normal);

    float specular =
        pow(
            max(
                dot(
                    viewDir,
                    reflectDir),
                0.0),
            64.0);

    //--------------------------------
    // Combine
    //--------------------------------

    return
        baseColor *
        (ambient + diffuse)
        +
        vec3(specular);
}
void main()
{
    // Entry and exit points from backface texture
    vec2 uv=gl_FragCoord.xy/screenSize;
    vec3 backPos=texture(backfaceTex,uv).rgb;
    vec3 frontPos=TexCoord;
    
    vec3 rayDir=backPos-frontPos;
    float rayLen=length(rayDir);
    if(rayLen<=.000001)
    {
        FragColor=vec4(0.);
        return;
    }
    
    rayDir=normalize(rayDir);
    vec3 samplePos=frontPos;
    vec4 accum=vec4(0.);
    
    int steps=int(min(float(MAX_STEPS),max(1.,rayLen/STEP_SIZE)));
    float stepSize=rayLen/float(steps);
    
    for(int i=0;i<steps;++i)
    {
        if(any(lessThan(samplePos,vec3(0.)))||any(greaterThan(samplePos,vec3(1.))))
        break;
        
        //float density=texture(volumeTex,samplePos).r;
        float t1ce =
        texture(
            volumeTex,
            samplePos).r;

        float flair =
            texture(
                flairTex,
                samplePos).r;

        float label=texture(labelTex,samplePos).r;

        float density;

        if(label > 0.5)
        {
            if(useFlair)
            {
                density =
                    max(
                        t1ce,
                        flair);
            }
            else
            {
                density =
                    t1ce;
            }
        }
        else
        {
            density =
                t1ce;
        }
        
        vec3 gradient=computeGradient(samplePos);
        float boundary = 0.0;

        if(useBoundary)
        {
            boundary =
                computeBoundaryStrength(
                    gradient);
        }
        vec3 normal =
        length(gradient) > 0.0001
        ?
        normalize(gradient)
        :
        vec3(0.0,0.0,1.0);

        vec3 lightDir =
            normalize(
                lightPos -
                WorldPos);

        vec3 viewDir =
            normalize(
                cameraPos -
                WorldPos);
        
        vec4 sampleColor=transferFunction(density,flair, label,boundary);
        if(useIllumination)
        {
            sampleColor.rgb =
                applyPhongLighting(
                    sampleColor.rgb,
                    normal,
                    lightDir,
                    viewDir);
        }
        sampleColor.rgb *=
        (
            1.0 +
            boundary *
            0.5
        );
        vec3 glowColor=mix(sampleColor.rgb,vec3(1.),.4);
        float glowWeight = smoothstep( 0.2, 0.8, boundary);
        sampleColor.rgb += glowColor * glowWeight * 0.8;
        
        accum.rgb+=(1.-accum.a)*sampleColor.rgb*sampleColor.a;
        accum.a+=(1.-accum.a)*sampleColor.a;
        
        if(accum.a>.98)break;
        
        samplePos+=rayDir*stepSize;
    }
    
    FragColor=accum;
}

