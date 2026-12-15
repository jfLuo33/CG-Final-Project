#pragma once
#include <string>
namespace campus {
inline const std::string atmosphere=R"GLSL(#version 330 core
uniform vec3 sun, keyDir, eye;
uniform sampler2D grain, panorama;
uniform float cover, drift;

float daylight() { return smoothstep(-.15,.18,sun.y); }
float night() { return 1.-smoothstep(-.13,.015,sun.y); }
float sunset() { return (1.-smoothstep(.015,.41,abs(sun.y)))*smoothstep(-.18,.015,sun.y); }
vec3 directLight() {
    vec3 light=mix(vec3(3.32,1.05,.31),vec3(2.82,2.56,2.26),smoothstep(.015,.51,sun.y));
    return light*smoothstep(.0,.19,sun.y)+vec3(.025,.041,.081)*night();
}
vec3 diffuseSky(float up) {
    vec3 day=mix(vec3(.36,.30,.24),vec3(.43,.61,.84),up*.5+.5);
    day=mix(day,vec3(.58,.62,.65),cover*cover*.74);
    return mix(vec3(.032,.052,.095)*(.89+.3*up),day,daylight()*(1.-.56*sunset()))
        +vec3(.23,.054,.003)*sunset()*(.65-.35*up);
}
vec3 horizon(vec3 ray) {
    float facing=max(0.,dot(ray,sun));
    vec3 clear=mix(vec3(.015,.031,.07),vec3(.63,.81,1.02),daylight());
    vec3 amber=vec3(.58,.214,.096)+vec3(1.44,.48,.041)*pow(facing,7.);
    return mix(clear,amber,sunset());
}
float valueNoise(vec2 p) {
    vec2 f=fract(p);
    return textureLod(grain,(floor(p)+f*f*(3.-2.*f)+.5)/256.,0.).r;
}
vec2 wind() { return vec2(-drift,-.37*drift); }
vec2 cloudCoord(vec3 origin,vec3 ray) {
    return (origin.xz+ray.xz*(905.-origin.y)/max(.021,ray.y))*.00142+wind()+vec2(23.6,71.);
}
const mat2 spin=mat2(1.64,1.25,-1.25,1.64);
float mass(vec2 p) {
    return .54*valueNoise(p)+.26*valueNoise(spin*p)+.13*valueNoise(spin*spin*p)+.07*valueNoise(spin*spin*spin*p);
}
float threshold() {return .902-.715*cover;}
float shadowCloud(vec3 pos) {
    if (cover<.005 || sun.y<.01) return 1.;
    float v=mass(cloudCoord(pos,sun));
    return 1.-.73*smoothstep(threshold()-.055,threshold()+.18,v)*smoothstep(0.,.22,cover);
}
vec3 skyColor(vec3 ray, bool detail) {
    float h=max(ray.y,0.);
    float mu=clamp(dot(ray,sun),-1.,1.);
    float toward=max(mu,0.);
    float glow=pow(toward,8.);
    float dusk=sunset(),day=daylight();
    vec3 rim=horizon(ray);
    vec3 zenith=mix(vec3(.002,.007,.025),vec3(.038,.168,.47),day*(1.-.76*dusk));
    vec3 sky=mix(zenith,rim,exp(-5.7*h));
    sky+=dusk*vec3(1.,.18,.016)*exp(-8.*h)*(.19+glow);
    sky+=mix(vec3(1.,.29,.024),vec3(.91,.87,.76),smoothstep(.06,.36,sun.y))
        *(.27*glow+.55*pow(toward,120.)+1.8*pow(toward,1300.))*smoothstep(-.12,.08,sun.y);
    if (detail && night()>.001) {
        vec2 st=ray.xz/(.3+h)*460.;
        float star=textureLod(grain,(floor(st)+.5)/256.,0.).r;
        sky+=night()*smoothstep(.982,1.,star)*exp(-65.*dot(fract(st)-.5,fract(st)-.5))*smoothstep(.12,.7,h)*.37;
    }
    sky+=night()*vec3(.63,.80,1.)*(.16*pow(max(0.,-mu),155.)+3.*(1.-smoothstep(-.99998,-.99996,mu)));
    sky+=vec3(19.,15.,10.)*smoothstep(.99994,.999965,mu)*smoothstep(-.01,.06,sun.y);
    if (h>.013 && cover>.001) {
        vec2 p=cloudCoord(eye,ray);
        float bias=smoothstep(.022,.19,h)*smoothstep(.0,.22,cover);
        vec3 shade=mix(vec3(.014,.025,.052),vec3(.34,.43,.59),day*(1.-.83*dusk));
        vec3 bright=mix(vec3(1.12,1.03,.97),vec3(1.4,.41,.055),dusk)*smoothstep(-.14,.28,sun.y);
        if (detail) {
            vec2 upper=(p-wind())*vec2(.7,3.7)+wind()*.51;
            float veil=smoothstep(.52,.85,mass(upper))*.26;
            sky=mix(sky,shade+bright*.77,veil*bias);
            // Integrate a 160 m layer from base to top. The top erodes faster than the base.
            float trans=1.;
            vec3 sum=vec3(0.);
            vec2 slope=ray.xz*.156/max(.11,h);
            float jitter=textureLod(grain,gl_FragCoord.xy/256.,0.).r*.12+.44;
            float floorDensity=threshold();
            for(int j=0;j<14;j++) {
                float t=(float(j)+jitter)/14.;
                vec2 x=p+slope*(t-.5);
                vec2 warp=vec2(valueNoise(x*6.23),valueNoise(x*7.2+31.))-.5;
                x+=.099*warp;
                float body=mass(x);
                vec2 q=spin*spin*spin*spin*x+vec2(t*2.,-t*3.)+wind()*.35;
                float ripple=(valueNoise(q)-.5)*.084+(valueNoise(spin*q)-.5)*.051;
                float den=body+ripple-floorDensity+.044-.27*t*t-.088*exp(-22.*t);
                if (den<.0) continue;
                float opacity=1.-exp(-den*1.93/max(.4,h));
                float intoCloud=mass(x+keyDir.xz*.24)-floorDensity;
                float sunward=exp(-max(0.,intoCloud-.11*t)*6.);
                float light=(.16+1.28*sunward+.48*t)*(.35+t);
                vec3 scatter=shade*(.55+.85*t)+bright*(light+glow*1.35*sunward);
                scatter+=vec3(.78,.155,.036)*dusk*(.34+glow)*sunward;
                sum+=trans*opacity*scatter;
                trans*=1.-opacity;
                if (trans<.012) break;
            }
            sky=mix(sky,sum+trans*sky,bias);
        } else {
            float v=mass(p);
            sky=mix(sky,shade+bright*.62,bias*smoothstep(threshold()-.05,threshold()+.13,v));
        }
    }
    return mix(rim,sky,smoothstep(-.023,.022,ray.y));
}
)GLSL";
inline const std::string mainShader=atmosphere+R"GLSL(
in vec3 world, n, base;
in vec2 tex;
flat in int kind;
out vec4 color;
uniform mat4 light;
uniform samplerCube environment;
uniform sampler2D pools;
uniform bool capture, useProbe;
uniform sampler2DShadow shadowMap;
uniform sampler2D foliage, dorm, letters;
uniform sampler2DArray albedoMaps, normalMaps;
uniform bool shadowEnabled, highlighted, whiteModel;
uniform float fogStart;

float shade(vec3 normal) {
    vec3 p=(light*vec4(world,1)).xyz*.5+.5;
    if (!shadowEnabled || p.z>=1.0 || p.z<=0.0) return 1.0;
    float edge=max(abs(p.x-.5),abs(p.y-.5));
    if (edge>.5) return 1.0;
    float lit=0;
    float bias=max(.000021,.00012*(1.0-abs(dot(normal,keyDir))));
    vec2 pixel=1.0/vec2(textureSize(shadowMap,0));
    for (int i=-1;i<=1;i++) for(int j=-1;j<=1;j++)
        lit+=texture(shadowMap,vec3(p.xy+vec2(i,j)*pixel,p.z-bias));
    return mix(lit/9.,1.,smoothstep(.45,.5,edge));
}
vec2 skyUV(vec3 v) {
    float az=atan(v.z,v.x);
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
    float lit=shade(N)*shadowCloud(world);
    vec2 local=texture(pools,world.xz/1024.+.5).rg;
    float pool=local.x*(1.-smoothstep(1.,6.,world.y));
    vec3 nightLight=vec3(3.3,1.88,.85)*pool*night();
    vec3 emission=vec3(0.);
    float glassMask=0.;
    vec3 col=pow(base,vec3(2.2));
    float rough=.78,ao=1.;
    float dist=length(eye-world);
    vec3 X=vec3(1,0,0),Z=vec3(0,0,1),Y=vec3(0,1,0);
    vec3 T=abs(N.y)>.9?X:normalize(cross(Y,N));
    vec3 B=cross(N,T);
    vec2 flatUv=vec2(dot(world,T),dot(world,B));
    float mottling=mass(world.xz*.085+10.);
    vec3 mist=horizon(-V)*.54;
    float haze=1.-exp(-max(0.,dist-.24*fogStart)*(.00081+.00045*cover));
    if (world.y < -10.1) {
        vec2 chart=world.xz/35.;
        float lines=max(grid(chart.x,.005),grid(chart.y,.005));
        float halo=smoothstep(210.,690.,length(world.xz));
        color=vec4(mix(mist*.74,vec3(.43,.51,.52)+halo*.18-.045*lines-.15*(1.-lit),step(1000.,fogStart)),1.);
        return;
    }
    if (kind==8) {
        vec4 leaf=texture(foliage,vec2(tex.x,1.-tex.y));
        if (leaf.a<.41) discard;
        col=leaf.rgb*base*vec3(.71,.65,.55);
        col=mix(col,vec3(dot(col,vec3(.25,.60,.15))),.38);
        col*=.74+.48*mottling;
        vec3 d=normalize(vec3(.2,.8,.3)+N*.35);
        float sss=pow(max(0.,dot(-V,keyDir)),4.);
        float wrap=.34+.66*max(dot(keyDir,d),0.);
        vec3 leafy=col*(diffuseSky(.54)*.76+directLight()*lit*wrap*.74+nightLight*.46);
        leafy+=col*vec3(.34,.42,.19)*directLight()*sss*(.1+lit);
        color=vec4(mix(leafy,mist,haze),1.);
        return;
    }
    if (kind==1) {
        col=textured(0,world.xz/7.1,X,-Z,1.,N)*vec3(.38,.64,.26);
        vec3 patchColor=texture(albedoMaps,vec3(world.zx*.089,0)).rgb;
        col=mix(col,patchColor*vec3(.54,.53,.32),smoothstep(.24,.73,mottling)*.77);
        col*=.55+.75*mottling;
    } else if (kind==2) {
        col=textured(1,world.xz/6.4,X,-Z,1.,N)*.74;
        col*=.69+.5*mottling;
        rough=.52+.25*mottling;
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
            glassMask=.75;
            float inner=1.-max(grid((pane.x-.155)*5.,.029),grid((pane.y-.56)*7.,.033));
            float curtain=mix(.29,1.,smoothstep(.015,.26,col.g));
            float bulb=smoothstep(.18,.62,pane.y)*.62+.38;
            emission=night()*smoothstep(.48,.59,seed)*vec3(1.14,.65,.285)*bulb*curtain*inner;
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
        glassMask=1.-bars;
        float unit=textureLod(grain,(floor(vec2(dot(world,T)/4.5,world.y/3.5))+.5)/256.,0.).r;
        float lamps=grid(projected.y*.56,.019)*.9+.2;
        emission=vec3(1.35,.86,.42)*night()*glassMask*smoothstep(.24,.38,unit)*lamps*curtains*shadeBand;
        col=mix(back*.72,vec3(.022,.065,.053),bars);
        rough=mix(.21,.59,bars);
    } else if (kind==16) {
        rough=.26;
    } else if (kind==4 || kind==7) {
        float framing=max(grid(tex.x*3.,.021),grid(tex.y*2.,.017));
        vec3 glass=vec3(.045,.068,.074)+vec3(.10,.11,.09)*textureLod(grain,(floor(tex)+.5)/256.,0.).x;
        float wall=kind==7?0.:max(grid(tex.x,.057),grid(tex.y,.13));
        col=mix(glass,vec3(.42,.39,.34),framing);
        col=mix(col,texture(albedoMaps,vec3(flatUv/3.,3.)).rgb*1.6,wall);
        glassMask=1.-max(wall,framing);
        vec2 room=floor(vec2(dot(world,T)*.29,world.y/3.3));
        float unit=valueNoise(room+floor(world.xz*.016));
        emission=night()*glassMask*vec3(.82,.45,.19)*smoothstep(.51,.63,unit);
        rough=mix(.17,.83,max(wall,framing));
    } else if (kind==18) {
        emission=night()*vec3(12.,7.2,3.65);
    }
    if (kind==12) emission+=night()*col*.48;
    if (kind==11 || kind==5 || kind==13 || kind==14 || kind==17 || kind==3 || kind==6) {
        // Staining below ledges and dampness close to the ground.
        vec2 surface=vec2(dot(world,T),world.y);
        float streak=mass(surface*vec2(3.6,.29));
        float grime=smoothstep(.34,.80,streak);
        float foot=1.-smoothstep(0.,.55+grime*.9,world.y);
        float dirt=mix(.33*grime+.24*foot,.36*mottling,abs(n.y));
        col*=1.04-vec3(.96,1.,1.06)*dirt*.57;
        rough=clamp(rough+.24*(streak-.5),.15,.95);
    }
    if (whiteModel && world.y>.25) {col=vec3(.77);rough=.84;glassMask=0.;emission=vec3(0);}
    if (highlighted) col=mix(col,vec3(.98,.45,.064),.36);
    float NoL=max(dot(N,keyDir),0.);
    float NoV=max(dot(N,V),0.);
    vec3 H=normalize(keyDir+V);
    float NoH=max(dot(N,H),0.);
    float r2=rough*rough*rough*rough;
    float denom=NoH*NoH*(r2-1.)+1.;
    float D=r2/(3.14159*denom*denom);
    float k=(rough+1.)*(rough+1.)/8.;
    float vis=.25/max(.002,(NoV*(1.-k)+k)*(NoL*(1.-k)+k));
    float F=.04+.96*pow(1.-clamp(dot(V,H),0.,1.),5.);
    vec3 sunlight=directLight()*NoL*lit;
    vec3 ambient=diffuseSky(N.y);
    ambient*=mix(1.,.43,min(local.y,1.)*(1.-smoothstep(.2,5.,world.y)));
    // Warm light bounced off the ground, cool skylight in recesses.
    ambient+=vec3(.13,.073,.038)*daylight()*(1.-max(0.,N.y))*smoothstep(0.,.45,sun.y);
    ambient*=mix(.73,1.,smoothstep(.02,1.55,world.y));
    ambient+=nightLight*(.46+.54*max(N.y,0.));
    vec3 result=col*ambient*ao+sunlight*(col+min(D*vis*F,2.))+emission;
    vec3 R=reflect(-V,N);
    if (!capture && !whiteModel) {
        float fresnel=pow(1.-clamp(NoV,0.,1.),5.);
        if (glassMask>.01 || kind==16) {
            vec4 env=vec4(0.);
            if (useProbe) env=textureLod(environment,normalize(R+.29*(-V)),rough*5.);
            vec3 spec=env.rgb+(1.-env.a)*skyColor(R,false);
            result+=spec*(.19+.62*fresnel)*(kind==16?.7:glassMask)*vec3(.74,.94,1.);
        } else {
            vec3 spec=min(vec3(1.6),textureLod(panorama,skyUV(R),rough*7.).rgb)*daylight();
            result+=spec*(.025+.48*fresnel)*(1.-rough)*(.15+.85*lit);
        }
    }
    color=vec4(mix(result,mist,haze),1.);
}
)GLSL";

constexpr char fullscreenVertex[]=R"GLSL(#version 330 core
out vec2 uv;
void main() {
    uv=vec2((gl_VertexID<<1)&2,gl_VertexID&2);
    gl_Position=vec4(uv*2.-1.,0.,1.);
}
)GLSL";
inline const std::string postShader=atmosphere+R"GLSL(
in vec2 uv;
out vec4 outColor;
uniform sampler2D sceneColor, depths;
uniform mat4 inverseVP;

uniform bool plan;
uniform vec3 disk;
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
    vec4 sampleColor=texture(sceneColor,uv);
    vec3 rgb=sampleColor.rgb;
    if (sampleColor.a<.999) rgb+=(1.-sampleColor.a)*skyColor(ray,true);
    if (z<.9999999) {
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
        rgb*=1.-min(.65,occ*.21);
        // Broad second radius catches overhangs and the deep gallery floors.
        float farAO=0.;
        for (int i=0;i<8;i++) {
            float a=rotation+float(i)*2.4;
            vec2 coord=uv+vec2(cos(a),sin(a))*stepSize*radius*(1.+.34*float(i));
            vec3 v=point(coord,texture(depths,coord).r)-p;
            float l=length(v);
            farAO+=max(0.,dot(v,normal)/max(.001,l)-.1)*(1.-smoothstep(.45,7.,l));
        }
        rgb*=1.-min(.37,farAO*.103);
    }
    // Short depth-aware radial integration, only when the sun is in the viewport.
    if (!plan && disk.z>0. && sun.y>.0 && all(lessThan(abs(disk.xy-.5),vec2(.5)))) {
        vec2 delta=disk.xy-uv;
        float edge=1.-smoothstep(.41,.5,max(abs(disk.x-.5),abs(disk.y-.5)));
        float visible=0.;
        for (int i=0;i<14;i++) {
            vec2 at=uv+delta*(1.-.0029*float(i*i));
            vec4 scene=texture(sceneColor,at);
            visible+=(1.-scene.a)*(1.-.055*float(i));
        }
        float atten=exp(-6.8*length(delta*vec2(1.5,1.)));
        float cloud=shadowCloud(eye);
        rgb+=vec3(1.,.58,.19)*edge*atten*visible*.035*cloud*cloud*smoothstep(.01,.084,sun.y);
    }
    if (night()>.01 && !plan) {
        vec2 pixel=1./vec2(textureSize(sceneColor,0));
        vec3 bloom=vec3(0.);
        for (int i=0;i<16;i++) {
            float a=float(i)*2.4;
            vec2 st=uv+vec2(cos(a),sin(a))*pixel*(1.+float(i)*.85);
            bloom+=max(vec3(0.),texture(sceneColor,st).rgb-.46);
        }
        rgb+=bloom*.014*night();
    }
    float vignette=1.-.32*dot(uv-.5,uv-.5);
    vec3 mapped=tonemap(rgb*(plan?.98:.84+.68*night())*vignette);
    float dither=textureLod(grain,gl_FragCoord.xy/256.,0.).r-.5;
    outColor=vec4(pow(mapped,vec3(1./2.2))+dither/255.,1.);
}
)GLSL";
}
