#version 430 core

in vec3 TexCoord;
in vec3 WorldPos;

out vec4 FragColor;

uniform sampler3D volumeTex;
uniform sampler2D backfaceTex;
uniform vec2 screenSize;

uniform vec3 cameraPos;
uniform vec3 lightPos;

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
    float h=1./128.;
    float xp=texture(volumeTex,pos+vec3(h,0,0)).r;
    float xm=texture(volumeTex,pos-vec3(h,0,0)).r;
    float yp=texture(volumeTex,pos+vec3(0,h,0)).r;
    float ym=texture(volumeTex,pos-vec3(0,h,0)).r;
    float zp=texture(volumeTex,pos+vec3(0,0,h)).r;
    float zm=texture(volumeTex,pos-vec3(0,0,h)).r;
    return vec3(xp-xm,yp-ym,zp-zm);
}

vec4 transferFunction(float density,float label,float boundary)
{
    vec3 color=semanticColor(label);
    float opacity=density*semanticOpacity(label);
    opacity+=boundary*.15;
    opacity=clamp(opacity,0.,1.);
    return vec4(color,opacity);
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
        
        float density=texture(volumeTex,samplePos).r;
        float label=texture(labelTex,samplePos).r;
        
        vec3 gradient=computeGradient(samplePos);
        float boundary=clamp(length(gradient)*4.,0.,1.);
        vec3 normal=length(gradient)>.0001?normalize(gradient):vec3(0.,0.,1.);
        
        vec4 sampleColor=transferFunction(density,label,boundary);
        vec3 glowColor=mix(sampleColor.rgb,vec3(1.),.4);
        sampleColor.rgb+=boundary*glowColor*.5;
        
        accum.rgb+=(1.-accum.a)*sampleColor.rgb*sampleColor.a;
        accum.a+=(1.-accum.a)*sampleColor.a;
        
        if(accum.a>.98)break;
        
        samplePos+=rayDir*stepSize;
    }
    
    FragColor=accum;
}

