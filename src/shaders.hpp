#pragma once
namespace campus {
constexpr char mainShader[]=R"GLSL(#version 330 core
in vec3 world, n, base;
in vec2 tex;
flat in int kind;
out vec4 color;
uniform mat4 light;
uniform vec3 sun, eye;
uniform sampler2DShadow shadowMap;
uniform sampler2D grain, panorama, foliage, dorm, letters;
uniform sampler2DArray albedoMaps, normalMaps;
uniform bool shadowEnabled, highlighted, whiteModel;
uniform float fogStart;

float shade(vec3 normal) {
    vec3 p=(light*vec4(world,1)).xyz*.5+.5;
    if (!shadowEnabled || p.z>=1.0 || p.z<=0.0) return 1.0;
    float edge=max(abs(p.x-.5),abs(p.y-.5));
    if (edge>.5) return 1.0;
    float lit=0;
    float bias=max(.000045,.00021*(1.0-abs(dot(normal,sun))));
    vec2 pixel=1.0/vec2(textureSize(shadowMap,0));
    for (int i=-1;i<=1;i++) for(int j=-1;j<=1;j++)
        lit+=texture(shadowMap,vec3(p.xy+vec2(i,j)*pixel,p.z-bias));
    return mix(lit/9.,1.,smoothstep(.45,.5,edge));
}
vec2 skyUV(vec3 v) {
    float az=atan(v.z,v.x)-atan(sun.z,sun.x);
    return vec2(az*.159155+.595,.5-asin(clamp(v.y,-1.,1.))*.31831);
}
float grid(float x,float w) {
    float dx=max(fwidth(x),.0001);
    return (1.-smoothstep(w,w+dx,abs(fract(x+.5)-.5)))*(1.-smoothstep(.13,.6,dx));
}
vec3 textured(int layer,vec2 uv,vec3 tangent,vec3 bitangent,float weight,inout vec3 normal) {
    vec3 v=texture(normalMaps,vec3(uv,layer)).rgb*2.-1.;
    normal=normalize(normal+weight*(v.x*tangent+v.y*bitangent));
    return texture(albedoMaps,vec3(uv,layer)).rgb;
}
void main() {
    vec3 V=normalize(eye-world);
    vec3 N=normalize(n);
    float lit=shade(N);
    vec3 col=pow(base,vec3(2.2));
    float rough=.78,ao=1.;
    float dist=length(eye-world);
    vec3 X=vec3(1,0,0),Z=vec3(0,0,1),Y=vec3(0,1,0);
    vec3 T=abs(N.y)>.9?X:normalize(cross(Y,N));
    vec3 B=cross(N,T);
    vec2 flatUv=vec2(dot(world,T),dot(world,B));
    float clouds=texture(grain,world.xz*.00017).r;
    if (world.y < -10.1) {
        vec2 chart=world.xz/35.;
        float lines=max(grid(chart.x,.005),grid(chart.y,.005));
        float halo=smoothstep(210.,690.,length(world.xz));
        color=vec4(vec3(.43,.51,.52)+halo*.18-.045*lines-.15*(1.-lit),1.);
        return;
    }
    if (kind==8) {
        vec4 leaf=texture(foliage,vec2(tex.x,1.-tex.y));
        if (leaf.a<.41) discard;
        col=leaf.rgb*base*vec3(.76,.73,.64);
        col=mix(col,vec3(dot(col,vec3(.25,.60,.15))),.26);
        vec3 d=normalize(vec3(.2,.8,.3)+N*.28);
        float sss=pow(max(0.,dot(-V,sun)),4.);
        float wrap=.42+.58*max(dot(sun,d),0.);
        vec3 leafy=col*(vec3(.32,.39,.52)+vec3(1.87,1.64,1.26)*lit*wrap);
        leafy+=col*vec3(1.5,1.32,.47)*sss*(.2+lit);
        color=vec4(mix(leafy,vec3(.53,.67,.80),smoothstep(fogStart,710.+fogStart,dist)),1.);
        return;
    }
    if (kind==1) {
        col=textured(0,world.xz/7.1,X,-Z,1.,N)*vec3(.38,.64,.26);
        col*=.65+.62*clouds;
    } else if (kind==2) {
        col=textured(1,world.xz/6.4,X,-Z,1.,N)*.74;
        rough=.56;
    } else if (kind==3) {
        col=textured(2,world.xz/5.1,X,-Z,.9,N)*vec3(1.,1.01,1.03);
    } else if (kind==5) {
        col=textured(3,flatUv/3.3,T,B,.67,N)*vec3(1.48,1.04,.97);
        ao=.74+.26*smoothstep(.0,2.2,world.y);
    } else if (kind==6 || kind==11) {
        col=textured(4,flatUv/5.,T,B,.68,N)*base*(kind==11?1.96:1.31);
        if (kind==6) col*=1.-.12*max(grid(flatUv.x*.5,.012),grid(flatUv.y*.5,.012));
    } else if (kind==9) {
        col=textured(5,tex,T,B,.85,N)*.65;
    } else if (kind==10) {
        // The tile represents four rooms across, three floors high.
        vec2 uv=vec2(tex.x*.25,1.-tex.y/3.);
        vec2 dx=dFdx(uv),dy=dFdy(uv);
        vec2 cell=floor(tex)+floor((world.xz-T.xz*dot(world,T))*.05+.37);
        float seed=textureLod(grain,(cell+.5)*.00390625,0.).r;
        uv.x+=floor(seed*4.)*.25;
        col=textureGrad(dorm,uv,dx,dy).rgb*vec3(1.07,1.,.94);
        ao=.78+.22*smoothstep(0.,.30,fract(1.-tex.y));
        vec2 pane=fract(tex);
        if (pane.x>.17 && pane.x<.78 && pane.y>.23 && pane.y<.72) {
            rough=.26;
            col*=mix(vec3(.48,.51,.55),vec3(1.23,1.13,1.),seed);
        }
    } else if (kind==12) {
        if (texture(letters,tex).r<.35) discard;
        col=pow(base,vec3(2.2))*1.25;
    } else if(kind==13 || kind==14 || kind==17) {
        vec2 uv=kind==17 ? world.xz : flatUv;
        vec2 unit=kind==17 ? vec2(.225,.11) : kind==13 ? vec2(.067) : vec2(.186,.06);
        vec2 tile=uv/unit;
        if(kind==17) tile.x+=.5*mod(floor(tile.y),2.);
        float grout=max(grid(tile.x,.003/unit.x),grid(tile.y,.003/unit.y));
        vec3 grainColor=textured(4,uv/3.7,T,B,.28,N);
        float speck=textureLod(grain,(floor(tile)+.5)/256.,0.).r;
        float fade=1.-smoothstep(9.,45.,dist);
        col*= (.84+.68*grainColor.r)*(.93+fade*.14*(speck-.5));
        col=mix(col,vec3(.135,.125,.12),grout*.44*(1.-smoothstep(.17,.70,max(fwidth(tile.x),fwidth(tile.y)))));
        rough=kind==17?.84:.48;
        ao=.71+.29*smoothstep(.0,1.3,world.y);
    } else if (kind==15) {
        float bars=max(grid(tex.x,.018),grid(tex.y,.025));
        float pane=textureLod(grain,(floor(tex)+.5)/256.,0.).r;
        vec2 projected=tex-vec2(dot(V,T),V.y)*.49/max(.35,dot(V,N));
        float shadeBand=.65+.35*smoothstep(.0,.46,fract(projected.y*.5));
        float curtains=mix(.5,1.,smoothstep(.18,.3,pane));
        vec3 back=mix(vec3(.38,.38,.33),col*.51,curtains)*shadeBand;
        back*=1.-.4*grid(projected.x*.5,.045);
        back+=vec3(.27,.21,.16)*grid(projected.y*.38,.009)*step(.57,pane);
        vec3 reflected=textureLod(panorama,skyUV(reflect(-V,N)),2.).rgb;
        col=mix(back+min(reflected,vec3(1.5))*.045,vec3(.022,.065,.053),bars);
        rough=mix(.21,.59,bars);
    } else if (kind==16) {
        rough=.26;
    } else if (kind==4 || kind==7) {
        vec2 f=fract(tex);
        float framing=max(grid(tex.x*3.,.021),grid(tex.y*2.,.017));
        vec3 glass=vec3(.045,.068,.074)+vec3(.10,.11,.09)*textureLod(grain,(floor(tex)+.5)/256.,0.).x;
        float wall=kind==7?0.:max(grid(tex.x,.057),grid(tex.y,.13));
        col=mix(glass,vec3(.42,.39,.34),framing);
        col=mix(col,texture(albedoMaps,vec3(flatUv/3.,3.)).rgb*1.6,wall);
        rough=mix(.17,.83,max(wall,framing));
    }
    if (whiteModel && world.y>.25) {col=vec3(.77);rough=.84;}
    if (highlighted) col=mix(col,vec3(.98,.45,.064),.36);
    float NoL=max(dot(N,sun),0.);
    float NoV=max(dot(N,V),0.);
    vec3 H=normalize(sun+V);
    float NoH=max(dot(N,H),0.);
    float r2=rough*rough*rough*rough;
    float denom=NoH*NoH*(r2-1.)+1.;
    float D=r2/(3.14159*denom*denom);
    float k=(rough+1.)*(rough+1.)/8.;
    float vis=.25/max(.002,(NoV*(1.-k)+k)*(NoL*(1.-k)+k));
    float F=.04+.96*pow(1.-clamp(dot(V,H),0.,1.),5.);
    vec3 sunlight=vec3(3.4,2.76,1.94)*NoL*lit;
    vec3 ambient=mix(vec3(.29,.28,.27),vec3(.44,.57,.76),N.y*.5+.5);
    vec3 result=col*ambient*ao+sunlight*(col+min(D*vis*F,2.));
    vec3 R=reflect(-V,N);
    vec3 spec=textureLod(panorama,skyUV(R),rough*7.).rgb;
    result+=spec*(.035+.66*pow(1.-NoV,5.))*(1.-rough)*(.20+.8*lit);
    float haze=smoothstep(fogStart,fogStart+650.,dist);
    result=mix(result,vec3(.59,.72,.84),haze*.97);
    color=vec4(result,1.);
}
)GLSL";

constexpr char fullscreenVertex[]=R"GLSL(#version 330 core
out vec2 uv;
void main() {
    uv=vec2((gl_VertexID<<1)&2,gl_VertexID&2);
    gl_Position=vec4(uv*2.-1.,0.,1.);
}
)GLSL";
constexpr char postShader[]=R"GLSL(#version 330 core
in vec2 uv;
out vec4 outColor;
uniform sampler2D sceneColor, depths, panorama;
uniform mat4 inverseVP;
uniform vec3 eye,sun;
uniform bool plan;
vec3 point(vec2 p,float d) {
    vec4 v=inverseVP*vec4(p*2.-1.,d*2.-1.,1.);
    return v.xyz/v.w;
}
vec3 tonemap(vec3 c) {
    c=max(vec3(0.),c);
    return clamp((c*(2.51*c+.03))/(c*(2.43*c+.59)+.14),0.,1.);
}
void main() {
    float z=texture(depths,uv).r;
    vec3 p=point(uv,z),ray=normalize(p-eye);
    vec3 rgb=texture(sceneColor,uv).rgb;
    if (z>=.9999999) {
        float a=atan(ray.z,ray.x)-atan(sun.z,sun.x);
        vec2 st=vec2(a*.159155+.595,.5-asin(clamp(ray.y,-1.,1.))*.31831);
        rgb=textureLod(panorama,st,0.).rgb*1.27;
        rgb+=vec3(1.,.79,.48)*pow(max(0.,dot(ray,sun)),90.)*.48;
    } else {
        // Depth-based contact occlusion over a bounded world-space radius.
        vec3 dx=dFdx(p),dy=dFdy(p);
        vec3 normal=normalize(cross(dx,dy));
        float radius=clamp(.97*float(textureSize(depths,0).y)/max(length(eye-p),1.),3.,38.);
        float occ=0.;
        vec2 stepSize=1./vec2(textureSize(depths,0));
        float rotation=6.283*fract(52.982*fract(dot(gl_FragCoord.xy,vec2(.06711,.00584))));
        for (int i=0;i<12;++i) {
            float a=rotation+2.4*float(i);
            vec2 coord=uv+vec2(cos(a),sin(a))*stepSize*radius*(float(i)+1.)/12.;
            vec3 v=point(coord,texture(depths,coord).r)-p;
            float l=length(v);
            occ+=max(0.,dot(v,normal)/max(l,.0001)-.09)*(1.-smoothstep(.14,2.8,l));
        }
        rgb*=1.-min(.55,occ*.15);
    }
    float vignette=1.-.27*dot(uv-.5,uv-.5);
    vec3 mapped=tonemap(rgb*(plan?.98:.93)*vignette);
    outColor=vec4(pow(mapped,vec3(1./2.2)),1.);
}
)GLSL";
}
