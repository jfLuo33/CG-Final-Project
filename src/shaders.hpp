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
    vec3 light=mix(vec3(3.12,1.16,.41),vec3(2.51,2.36,2.16),smoothstep(.015,.51,sun.y));
    return light*smoothstep(.0,.19,sun.y)+vec3(.025,.041,.081)*night();
}
vec3 diffuseSky(float up) {
    vec3 day=mix(vec3(.329,.288,.247),vec3(.472,.609,.77),up*.5+.5);
    // A bright overcast dome fills the shadows as direct sun is attenuated.
    float cloudy=smoothstep(.42,.97,cover);
    day=mix(day,vec3(.81,.86,.91)*(.83+.17*up),cloudy*.92);
    return mix(vec3(.052,.074,.132)*(.89+.3*up),day,daylight()*(1.-.53*sunset()))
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
    float cloud=smoothstep(threshold()-.055,threshold()+.18,v)*smoothstep(0.,.22,cover);
    return 1.-mix(.73,.956,smoothstep(.55,1.,cover))*cloud;
}
vec3 skyColor(vec3 ray, bool detail) {
    float h=max(ray.y,0.);
    float mu=clamp(dot(ray,sun),-1.,1.);
    float toward=max(mu,0.);
    float glow=pow(toward,8.);
    float dusk=sunset(),day=daylight();
    vec3 rim=horizon(ray);
    vec3 zenith=mix(vec3(.003,.011,.043),vec3(.064,.198,.45),day*(1.-.76*dusk));
    vec3 sky=mix(zenith,rim,exp(-4.38*h));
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
            vec2 upper=(p-wind())*vec2(1.3,3.2)+wind()*.51;
            upper.y+=.53*mass(upper*1.17);
            float veil=smoothstep(.52,.85,mass(upper))*.16;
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
uniform float fogStart, texelSize;
uniform vec4 portal, passage;

float shade(vec3 normal) {
    vec3 p=(light*vec4(world,1)).xyz*.5+.5;
    if (!shadowEnabled || p.z>=1.0 || p.z<=0.0) return 1.0;
    float edge=max(abs(p.x-.5),abs(p.y-.5));
    if (edge>.5) return 1.0;
    // Correct the depth at each PCF tap to the tangent plane of the receiver.
    float lit=0.;
    vec3 slope=(light*vec4(normal,0)).xyz;
    float cosine=abs(dot(normal,keyDir));
    vec2 grad=slope.xy*inversesqrt(max(.00000001,dot(slope.xy,slope.xy)))*
        sqrt(max(0.,1.-cosine*cosine))/max(.26,cosine)*sign(slope.z);
    float bias=(.0037+texelSize*(.096+.44*(1.-cosine)))/1899.;
    vec2 pixel=1.0/vec2(textureSize(shadowMap,0));
    for (int i=-1;i<=1;i++) for(int j=-1;j<=1;j++){
        vec2 tap=vec2(i,j)*1.15;
        float weight=(i==0?2.:1.)*(j==0?2.:1.);
        lit+=weight*texture(shadowMap,vec3(p.xy+tap*pixel,p.z-bias-dot(grad,tap)*texelSize/1899.));
    }
    return mix(lit/16.,1.,smoothstep(.45,.5,edge));
}
vec2 skyUV(vec3 v) {
    float az=atan(v.z,v.x);
    return vec2(az*.159155+.595,.5-asin(clamp(v.y,-1.,1.))*.31831);
}
float grid(float x,float w) {
    float dx=max(fwidth(x),.0001);
    float d=abs(fract(x+.5)-.5);
    w+=.087*dx;
    return clamp((w+.5*dx-d)/dx,0.,min(1.,2.*w/dx))*(1.-smoothstep(.17,.74,dx));
}
vec3 textured(int layer,vec2 uv,vec3 tangent,vec3 bitangent,float weight,inout vec3 normal) {
    vec3 v=texture(normalMaps,vec3(uv,layer)).rgb*2.-1.;
    normal=normalize(normal+weight*(v.x*tangent+v.y*bitangent));
    return texture(albedoMaps,vec3(uv,layer)).rgb;
}
// The glass of each shop or hall sits behind real mullions. Intersect a
// viewing ray with a shallow virtual room. This stays in the exterior pass.
vec3 hallInterior(vec3 V, vec3 N, vec3 T, vec2 st, int style, out vec3 radiance) {
    bool storefront=style==25 || st.y<0.;
    if (style!=24) st.x=dot(world,T);
    float alt=mod(world.y-.14,4.53);
    vec2 ray=-vec2(dot(V,T),V.y)/max(dot(V,N),.19);
    float depth=storefront?3.7:6.9;
    float h=storefront?2.96:4.17;
    alt=clamp(alt,.13,h-.10);
    float horizontal=(ray.y>0.?h-alt:alt)/max(abs(ray.y),.001);
    float d=min(horizontal,depth);
    vec2 p=vec2(st.x,alt)+ray*d;
    vec2 ceiling=vec2(p.x,d);
    float unit=valueNoise(floor(vec2(dot(world,T)/6.5,world.y/4.53))+floor(world.xz*.003));
    float occupancy=mix(.08,1.,smoothstep(.21,.44,unit));
    if (world.y<4.53) occupancy=.71+.29*unit;
    vec3 lamp=mix(vec3(1.06,.847,.573),vec3(1.,.927,.833),unit)*
              (.162+.84*night())*occupancy;
    vec3 inside=vec3(.028,.042,.041);
    radiance=vec3(0.);
    if (horizontal<depth && ray.y>0.) {
        vec2 tiles=ceiling/vec2(1.2,.6);
        float seams=max(grid(tiles.x,.008),grid(tiles.y,.014));
        inside=vec3(.16,.174,.158)*(.77-.31*seams);
        vec2 light=abs(fract(ceiling/vec2(3.6,2.4))-.5);
        radiance+=lamp*(1.-smoothstep(.122,.153,light.x))*(1.-smoothstep(.063,.097,light.y))*2.78;
    } else if (horizontal>=depth) {
        float openings=(1.-grid(p.x*.68,.049))*smoothstep(.69,.74,p.y)*(1.-smoothstep(3.34,3.4,p.y));
        inside+=vec3(.051,.09,.10)*(.42+.65*unit)*openings;
        vec2 wall=vec2(p.x*.68,p.y*.46);
        float curtain=.41+.31*sin(p.x*3.74)+.19*cos(p.x*2.17);
        float lightSlot=(1.-grid(wall.x,.031))*(1.-grid(wall.y,.022));
        radiance+=lamp*openings*(.137+.332*curtain)*lightSlot*night();
    } else {
        inside=vec3(.082,.071,.053)*(.9-.24*max(grid(ceiling.x,.01),grid(ceiling.y,.01)));
    }
    vec2 q=vec2(st.x,alt)+ray*1.52;
    if (style==25) {
        // Product rows sit in front of the rear wall. Their spacing and
        // colours vary by bay. No photographic storefronts are projected.
        vec2 shelf=q/vec2(.164,.351);
        vec2 cell=floor(shelf);
        float sampleId=textureLod(grain,(cell+.5)/256.,0.).r;
        float stocked=step(.29,q.y)*(1.-step(1.99,q.y))*step(.14,fract(q.x/3.35))*step(1.52,d);
        float goods=step(.075,fract(shelf.x))*step(fract(shelf.y),.53+.39*sampleId);
        vec3 item=mix(vec3(.58,.118,.055),vec3(.082,.26,.21),step(.52,sampleId));
        item=mix(item,vec3(.68,.54,.24),step(.75,sampleId));
        item=mix(item,vec3(.79,.78,.65),step(.34,fract(shelf.y))*step(fract(shelf.y),.51));
        vec3 merch=mix(vec3(.07,.063,.048),item,goods);
        merch+=vec3(.47)*grid(shelf.y,.06);
        inside=mix(inside,merch*.66,stocked*.9);
        radiance+=stocked*lamp*merch*.54;
    } else {
        float nearD=step(1.52,d);
        float tables=max(step(.83,q.y)*step(q.y,.912),grid(q.x*.71,.019)*step(q.y,.86));
        float chairs=step(.09,fract(q.x*.88))*step(fract(q.x*.88),.5)*step(.61,q.y)*step(q.y,1.21);
        float silhouette=nearD*max(tables,chairs);
        inside=mix(inside,vec3(.081,.049,.031),silhouette);
        radiance*=1.-.897*silhouette;
        vec2 col=vec2(st.x,alt)+ray*3.68;
        float column=step(3.68,d)*step(.934,fract(col.x/5.34));
        inside=mix(inside,vec3(.079,.075,.063),column);
        radiance*=1.-.835*column;
        if (style==24) {
            // Separate ground-floor frosted panes, woven curtains and top blinds.
            vec2 fabric=vec2(st.x,alt)+ray*.21;
            float wave=sin(fabric.x*25.1+.26*sin(fabric.x*47.+.6*fabric.y));
            float amplitude=1.-smoothstep(.023,.2,fwidth(fabric.x));
            float fold=.73+.21*wave*amplitude;
            float open=smoothstep(.85,.99,valueNoise(floor(world.xz*.44)+.27));
            vec3 weave=vec3(.55,.544,.456)*fold;
            if(world.y>9.2) weave=vec3(.39,.436,.414)*(.96-.31*grid(fabric.y*7.71,.067));
            if (world.y<4.6) weave=vec3(.102,.157,.157);
            float amount=(1.-open)*smoothstep(.71,.91,alt)*.87;
            inside=mix(inside,weave,amount);
            radiance*=1.-.69*amount;
        }
    }
    radiance+=lamp*inside*(.09+.87*night());
    return inside*vec3(.663,.782,.76);
}
)GLSL"+R"GLSL(
void main() {
    vec3 V=normalize(eye-world);
    vec3 N=normalize(n);
    float lit=shade(N)*shadowCloud(world);
    vec2 local=texture(pools,world.xz/1024.+.5).rg;
    float pool=local.x*(1.-smoothstep(1.,6.,world.y));
    vec3 nightLight=vec3(2.56,1.51,.766)*pool*night();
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
    float altitude=smoothstep(56.,200.,eye.y);
    float airLength=max(0.,dist-mix(22.,.94*eye.y+137.,altitude));
    float haze=1.-exp(-airLength*(.00041+.00036*cover));
    haze*=1.-.59*smoothstep(240.,540.,eye.y);
    // At the far clip plane the ground and the atmospheric sky meet at the same radiance.
    if(dist>1270.) mist=mix(mist,skyColor(-V,false),smoothstep(1270.,2800.,dist));
    haze=mix(haze,1.,smoothstep(1090.,2440.,dist));
    if (world.y < -10.1) {
        vec2 chart=world.xz/35.;
        float lines=max(grid(chart.x,.005),grid(chart.y,.005));
        float halo=smoothstep(210.,690.,length(world.xz));
        color=vec4(mix(mist*.74,vec3(.43,.51,.52)+halo*.18-.045*lines-.15*(1.-lit),step(1000.,fogStart)),1.);
        return;
    }
    if (kind==21) {
        vec2 p=world.xz;
        float ripple=sin(p.x*3.6+p.y*.73+drift*2.1)+.5*sin(p.y*5.4-p.x*1.13-drift*3.7);
        vec3 R=reflect(-V,normalize(vec3(.045*ripple,1.,.072*sin(p.y*.78+ripple))));
        float fresnel=.09+.74*pow(1.-max(0.,V.y),4.);
        vec3 water=col*(diffuseSky(.84)+directLight()*lit*.52);
        water=mix(water,skyColor(R,false),fresnel);
        water+=directLight()*lit*pow(max(dot(R,keyDir),0.),197.)*.94;
        color=vec4(mix(water,mist,haze),1.);
        return;
    }
    if (kind==19) {
        float wrap=.4+.6*abs(dot(N,keyDir));
        vec3 leaf=col*(diffuseSky(.48)*.78+directLight()*lit*wrap+nightLight);
        leaf+=col*vec3(.51,.66,.17)*directLight()*lit*pow(max(0.,dot(-V,keyDir)),3.);
        color=vec4(mix(leaf*(.45+.76*tex.y),mist,haze),1.);
        return;
    }
    if (kind==8) {
        vec4 leaf=texture(foliage,vec2(tex.x,1.-tex.y));
        float facing=abs(dot(N,V));
        if (leaf.a*smoothstep(.025,.246,facing)<.41) discard;
        // Recover texture colour lost to transparent mip texels at the edges.
        col=leaf.rgb*base*vec3(.707,.769,.829)*min(1.36,1./leaf.a);
        col=mix(col,vec3(dot(col,vec3(.25,.60,.15))),.287);
        col*=(.68+.49*mottling)*(.75+.31*tex.y);
        vec3 d=normalize(vec3(.2,.8,.3)+N*.35);
        float sss=pow(max(0.,dot(-V,keyDir)),4.);
        float wrap=.34+.66*max(dot(keyDir,d),0.);
        float tips=smoothstep(.42,1.,tex.y);
        vec3 leafy=col*(diffuseSky(.54)*(.94+.22*tips)+directLight()*lit*wrap*.67+nightLight*.46);
        leafy+=col*vec3(.21,.23,.138)*daylight()*(.14+.86*tips)*(.51+.49*lit);
        leafy+=col*vec3(.25,.36,.157)*directLight()*sss*(.1+lit);
        color=vec4(mix(leafy,mist,haze),1.);
        return;
    }
    if (kind==1) {
        col=textured(0,world.xz/7.1,X,-Z,1.,N)*vec3(.38,.64,.26);
        vec3 patchColor=texture(albedoMaps,vec3(world.zx*.089,0)).rgb;
        col=mix(col,patchColor*vec3(.54,.53,.32),smoothstep(.24,.73,mottling)*.77);
        col*=.55+.75*mottling;
    } else if (kind==2) {
        // Blend differently oriented aggregate patterns, so cracks do not tile in rows.
        vec2 road=world.xz;
        mat2 rot=mat2(.8,.6,-.6,.8);
        vec3 large=textured(1,road/7.7,X,-Z,.62,N);
        vec3 fine=textured(1,rot*road/4.21,.8*X-.6*Z,-.6*X-.8*Z,.52,N);
        float roadPatch=smoothstep(.29,.72,valueNoise(road*.13));
        col=mix(large,fine,.13+.67*roadPatch);
        float grey=dot(col,vec3(.26,.61,.13));
        col=mix(col,vec3(grey),.52)*vec3(1.08,1.053,1.0)+vec3(.028);
        col*=.79+.45*mottling;
        // Lane UVs are distances in metres from the end and the nearest kerb.
        float endFade=smoothstep(.15,3.1,tex.x);
        float verge=(1.-smoothstep(.01,.46,tex.y))*endFade;
        float lane=(tex.y-1.23)*2.9;
        float worn=exp(-lane*lane)*endFade;
        col*=1.-verge*(.38+.26*roadPatch)+worn*.069;
        rough=.64+.17*mottling-.12*worn+.07*verge;
    } else if (kind==3) {
        // Light concrete paving has shallow joints and less chroma than the rock walls.
        vec2 slab=tex/vec2(.47,.47);
        float join=max(grid(slab.x,.010),grid(slab.y,.010));
        vec3 grit=textured(4,world.xz/3.47,X,-Z,.34,N);
        vec3 sand=texture(albedoMaps,vec3(world.xz*.54,2.)).rgb;
        float variation=valueNoise(floor(slab)+.37);
        float grey=dot(grit*.85+sand*.15,vec3(.28,.59,.13));
        col=mix(vec3(.354,.341,.31),col,.37)*(.74+.76*grey)*(.917+.166*variation);
        col*=mix(.72,1.121,mottling)*(1.-.59*join);
        rough=.77;
    } else if (kind==5) {
        col=textured(3,flatUv/3.3,T,B,.67,N)*vec3(1.48,1.04,.97);
        ao=.74+.26*smoothstep(.0,2.2,world.y);
    } else if (kind==6 || kind==11) {
        col=textured(4,flatUv/5.,T,B,.68,N)*base*(kind==11?1.96:1.31);
        if (kind==6) {
            vec2 panels=flatUv/vec2(4.42,6.35);
            float tone=valueNoise(floor(panels)+world.y*.021);
            col*=(.842+.182*tone+.087*mottling)*(1.-.38*max(grid(panels.x,.007),grid(panels.y,.005)));
        }
    } else if (kind==9) {
        col=textured(5,tex,T,B,.71,N)*.512;
        col=mix(col,vec3(dot(col,vec3(.28,.56,.16))),.45);
        col*=mix(vec3(.57,.62,.53),vec3(.93,1.02,1.10),smoothstep(.06,1.94,world.y));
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
    } else if(kind==22) {
        // A 2:1 herringbone bond. Adjacent diagonal pairs alternate their
        // long axis. Estimate derivatives before selecting the brick cell.
        vec2 q=mat2(.707107,.707107,-.707107,.707107)*world.xz/.108;
        vec2 cell=floor(q), uv=fract(q), pixel=fwidth(q);
        float k=mod(cell.x-cell.y,4.);
        vec2 offset=k<2.?vec2(k,0.):vec2(0.,3.-k);
        vec2 size=k<2.?vec2(2.,1.):vec2(1.,2.);
        vec2 edge=min(uv+offset,size-uv-offset);
        float dx=max(pixel.x,pixel.y);
        float mortar=(1.-smoothstep(.014,.019+dx*.82,min(edge.x,edge.y)))*(1.-smoothstep(.18,.8,dx));
        float speck=textureLod(grain,(cell-offset+.5)/256.,0.).r;
        float vary=(speck-.5)*(1.-smoothstep(.24,1.,dx));
        vec3 stone=textured(4,world.xz/2.4,X,-Z,.39,N);
        col=mix(col*(.74+stone.r+.41*vary),vec3(.096,.082,.072),mortar*.74);
        rough=.82;
    } else if(kind==13 || kind==14 || kind==17) {
        vec2 uv=kind==17 ? world.xz : flatUv;
        vec2 unit=kind==17 ? vec2(.225,.11) : kind==13 ? vec2(.067) : vec2(.186,.06);
        vec2 tile=uv/unit;
        if(kind==17) tile.x+=.5*mod(floor(tile.y),2.);
        float grout=max(grid(tile.x,.003/unit.x),grid(tile.y,.003/unit.y));
        vec3 grainColor=textured(4,uv/3.7,T,B,.28,N);
        float speck=textureLod(grain,(floor(tile)+.5)/256.,0.).r;
        float fade=1.-smoothstep(9.,45.,dist);
        col*= (.803+.68*grainColor.r)*(.93+fade*.231*(speck-.5));
        float age=mass(uv*vec2(.67,.325));
        vec3 mortar=kind==14 ? mix(col,vec3(.163,.156,.143),.65) : vec3(.121,.118,.114);
        col=mix(col,mortar,grout*.77);
        if (kind==14 && base.r>base.b*1.45){
            col=mix(col,vec3(dot(col,vec3(.275,.593,.132))),.118);
            // Thin efflorescence and isolated rain streaks on the warm tiles.
            float leach=smoothstep(.614,.79,age)*smoothstep(.49,.69,mass(uv*vec2(4.8,.42)));
            col=mix(col,vec3(.586,.498,.431),leach*.33);
        }
        rough=kind==17?.84:kind==14?.645:.49;
        ao=.71+.29*smoothstep(.0,1.3,world.y);
    } else if (kind==15) {
        float bars=max(grid(tex.x,.018),grid(tex.y,.025));
        float pane=textureLod(grain,(floor(tex)+.5)/256.,0.).r;
        vec2 projected=tex-vec2(dot(V,T),V.y)*.49/max(.35,dot(V,N));
        float shadeBand=.65+.35*smoothstep(.0,.46,fract(projected.y*.5));
        float curtains=mix(.5,1.,smoothstep(.18,.3,pane));
        float pleats=.76+.24*sin(projected.x*34.)*(1.-smoothstep(.005,.096,fwidth(projected.x)));
        vec3 back=mix(vec3(.55,.54,.46)*pleats,col*.56,curtains)*shadeBand;
        back+=vec3(.074,.103,.086)*smoothstep(.34,.77,fract(projected.y*.32))*(1.-bars);
        back*=1.-.4*grid(projected.x*.5,.045);
        back+=vec3(.27,.21,.16)*grid(projected.y*.38,.009)*step(.57,pane);
        glassMask=1.-bars;
        float unit=textureLod(grain,(floor(vec2(dot(world,T)/4.5,world.y/3.5))+.5)/256.,0.).r;
        float lamps=grid(projected.y*.56,.019)*.9+.2;
        emission=vec3(1.35,.86,.42)*night()*glassMask*smoothstep(.24,.38,unit)*lamps*curtains*shadeBand;
        col=mix(back*.72,vec3(.022,.065,.053),bars);
        rough=mix(.135+.083*pane,.59,bars);
    } else if (kind>=23 && kind<=25) {
        vec3 room=hallInterior(V,N,T,tex,kind,emission);
        float graininess=valueNoise(flatUv*vec2(2.3,.45));
        col=mix(room,col,.11);
        col*=.86+.22*graininess;
        glassMask=kind==25?.416:kind==24?.543:.7;
        rough=.072+.068*graininess;
    } else if(kind==26) {
        col*=.62;
        rough=.31;
        glassMask=.6;
        emission=vec3(.22,.29,.24)*(.58*daylight()+.24*night());
    } else if(kind==27) {
        rough=.29;
        glassMask=.28;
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
    if (kind==20) emission=vec3(1.48,1.17,.73)*(.23+2.31*night());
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
    ambient*=mix(1.,.66,min(local.y,1.)*(1.-smoothstep(.2,5.,world.y)));
    // Warm light bounced off the ground, cool skylight in recesses.
    ambient+=vec3(.13,.073,.038)*daylight()*(1.-max(0.,N.y))*smoothstep(0.,.45,sun.y);
    ambient*=mix(.83,1.,smoothstep(.02,1.55,world.y));
    if(kind==2) ambient+=vec3(.108,.106,.098)*daylight();
    ambient+=nightLight*(.46+.54*max(N.y,0.))*(1.-.64*glassMask);
    if(world.y<-.3) {
        // The roof screens skylight. The two nearest ceiling strips illuminate each bay.
        vec2 a=world.xz-portal.xy;
        float t=dot(a,portal.zw),across=abs(dot(a,vec2(-portal.w,portal.z)));
        float roof=smoothstep(-1.,10.,min(t-passage.x,-t))*(1.-smoothstep(passage.y,passage.y+.32,across));
        float dt=mod(t-passage.z+.5*passage.w,passage.w)-.5*passage.w;
        vec3 light=vec3(dt,max(0.,abs(across-3.42)-.96),.94+world.y);
        vec3 bounce=vec3(.86,.93,1.)*3.7/(5.+dot(light,light));
        ambient=mix(ambient,.23*diffuseSky(N.y)+bounce,roof);
    }
)GLSL"+R"GLSL(
    // Real ceiling fixtures on the three surveyed levels. Evaluate the nearest
    // cell of each row, in the same south-west and east frames as dining.py.
    vec2 ms=world.xz-vec2(-37.975,-3.875), zs=world.xz-vec2(89.9,81.375);
    vec2 m=vec2(dot(ms,vec2(.4740998,.8804711)),dot(ms,vec2(.8804711,-.4740998)));
    vec2 z=vec2(dot(zs,vec2(-.0633645,-.9979905))+12.,dot(zs,vec2(-.9979905,.0633645))-4.52);
    vec2 hall=z+vec2(-12.,4.52);
    vec2 west=mat2(-.74227568,.67009463,-.67009463,-.74227568)*(hall-vec2(-14.79362435,48.30947038));
    bool vestibule=west.y>3.83 && west.x> -5.08 && west.x<5.74 && hall.y>=40.87 &&
        west.y<7.43+.724*west.x && west.y>3.41+.263*west.x;
    bool third=((z.x>=-11.08 && z.x<42.12 && z.y>0. && z.y<36.47 && west.y>=4.496) || vestibule)
        && world.y>=.935 && world.y<4.89;
    bool ming=m.y>0. && m.y<135.9 && (m.y<52.?abs(m.x)<11.1:m.y<76.?abs(m.x)<19.1:m.y<108.?abs(m.x-5.)<14.1:abs(m.x-12.)<12.1) && world.y>4.54 && world.y<13.41;
    if(ming || third) {
        bool upper=ming && world.y>=9.07;
        vec2 q=third?vec2(23.52-z.y,z.x-2.2):m;
        float h=world.y-(third?.944:upper?9.08:4.55);
        float ht=third?3.21:upper?3.46:4.11;
        vec3 tone=upper?vec3(1.1,.917,.735):third?vec3(.972,.97,1.02):vec3(.977,1.,.986);
        vec2 cell=mod(q-vec2(upper||third?0.:1.36,2.19)+vec2(3.75,1.97),vec2(7.5,3.94))-vec2(3.75,1.97);
        if(third) cell.x=abs(cell.x)-1.65;
        vec3 ray=vec3(-cell.x,ht-h,-cell.y);
        vec3 axis=third?vec3(.9979905,0.,-.0633645):vec3(.4740998,0.,.8804711);
        vec3 normal=vec3(dot(N,axis),N.y,dot(N,cross(Y,axis)));
        float light=3.8/(2.75+dot(ray,ray));
        float bounce=.43+.19*N.y+.078*smoothstep(0.,.47,h);
        ambient=tone*(bounce+light*(.33+max(dot(normal,normalize(ray)),0.)));
        sunlight*=.18;
        if(!whiteModel && kind==20) emission=pow(base,vec3(2.2))*3.7;
        if(!whiteModel && kind==0 && h<.015 && N.y>.98) {
            if(third || upper) {
                vec2 board=q/vec2(.163,1.54);
                board.y+=floor(board.x)*.381;
                float seam=max(grid(board.x,.009),grid(board.y,.0018));
                float grain=mass(q*vec2(37.,1.82));
                col*=.84+.21*grain+.12*valueNoise(floor(board))-.27*seam;
            } else col*=1.-.38*max(grid(q.x/.66,.004),grid(q.y/.66,.004));
            vec2 reflected=q-vec2(dot(V,axis),dot(V,cross(Y,axis)))*ht/max(.11,V.y);
            vec2 r=mod(reflected-vec2(upper||third?0.:1.36,2.19)+vec2(3.75,1.97),vec2(7.5,3.94))-vec2(3.75,1.97);
            if(third) r.x=abs(r.x)-1.65;
            emission+=tone*(.117*exp(-dot(r,r)*1.61)+.037*exp(-dot(r,r)*.31));
            float dx=abs(q.x);
            float row=third?min(min(abs(q.x+5.76),abs(q.x+2.93)),abs(q.x-2.39-2.99*clamp(round((q.x-2.39)/2.99),0.,3.))):min(abs(dx-5.84),abs(dx-2.66));
            float run=q.y-(third?7.43:12.18);
            if(!third && run>14. && q.y<49.1)
                ao*=1.-.53*(1.-smoothstep(.31,1.14,row))*(1.-smoothstep(3.12,4.16,abs(mod(run,8.748)-3.44)));
        }
    }
    // Lighting for the stair, service hall and upper floors uses the Z11 facade frame.
    bool stair=hall.x>2.43 && hall.x<28.21 && hall.y>.70 && hall.y<4.55;
    float westBase=.944+4.176*clamp((west.x-2.43)/7.33,0.,1.);
    stair=stair || (west.x> -5.08 && west.x<17.71 && west.y>.13 && west.y<3.83 &&
        world.y>=westBase-.1 && world.y<westBase+3.30);
    bool link=hall.x>30. && hall.x<39.3 && abs(hall.y-37.-.264*(hall.x-30.))<4.;
    if (!third && world.y>.42 && world.y<13.71 &&
        (stair || link || (hall.x> -20.82 && hall.x<=30. && hall.y>=4.54 && hall.y<40.97 && west.y>=4.49))) {
        bool club=world.y>=9.48;
        vec3 tone=club?vec3(1.08,.96,.81):vec3(.96,1.,1.03);
        vec2 cell=mod(hall-vec2(0.,6.988)+vec2(3.,1.98),vec2(6.,3.96))-vec2(3.,1.98);
        float high=world.y-(club?9.52:world.y>=5.06?5.12:.944);
        float glow=3.6/(3.5+dot(cell,cell)+pow(max(0.,3.77-high),2.));
        ambient=tone*(.47+.203*N.y+glow*(.44+.52*max(N.y,0.)));
        if(stair)ambient+=vec3(.21,.186,.152)*daylight();
        sunlight*=stair?.58:.12;
        if(!whiteModel && kind==20)emission=pow(base,vec3(2.2))*2.21;
        if(!whiteModel && kind==0 && N.y>.97 && high<.024 && !stair) {
            if(club){
                vec2 plank=hall/vec2(.177,1.64);
                plank.y+=.48*floor(plank.x);
                col*=.83+.29*mass(hall*vec2(31.,2.1))+.084*valueNoise(floor(plank))-.26*max(grid(plank.x,.009),grid(plank.y,.002));
            } else col*=1.-.23*max(grid(hall.x/.72,.006),grid(hall.y/.72,.006));
        }
    }
    // Warm light from the recessed west lobby onto the stone steps at night.
    if(west.x> -6.5 && west.x<18. && west.y> -3. && west.y<3.84 && world.y<8.51) {
        float edge=smoothstep(-2.56,.55,west.y);
        float spread=1.-smoothstep(2.61,4.94,abs(west.x+1.75));
        float lightFalloff=1.-smoothstep(2.96,3.56,world.y-westBase);
        ambient+=vec3(.59,.481,.343)*(1.-daylight())*lightFalloff*
                 (edge*spread+.17*edge)*(1.+.31*N.y);
    }
    float sunTransmission=kind>=23 && kind<=25?.146:1.;
    vec3 result=col*ambient*ao+sunlight*(col*sunTransmission+min(D*vis*F,2.))+emission;
    vec3 R=reflect(-V,N);
    if (!capture && !whiteModel) {
        float fresnel=pow(1.-clamp(NoV,0.,1.),5.);
        if (glassMask>.01 || kind==16) {
            vec4 env=vec4(0.);
            if (useProbe) env=textureLod(environment,normalize(R-.16*V),rough*4.8);
            vec3 spec=env.rgb+(1.-env.a)*skyColor(R,false);
            result+=spec*(.175+.621*fresnel)*(kind==16?.74:glassMask)*vec3(.82,.945,.963);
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
// A separate oblique-view contact pass. Use the nearer derivative at depth
// discontinuities so a thin handrail does not darken the sky behind it.
constexpr char occlusionShader[]=R"GLSL(#version 330 core
in vec2 uv;
out vec2 contactDepth;
uniform sampler2D depths;
uniform mat4 inverseVP;
uniform vec3 eye;
uniform float focal;
vec3 unproject(vec2 st) {
    vec4 h=inverseVP*vec4(st*2.-1.,texture(depths,st).r*2.-1.,1.);
    return h.xyz/h.w;
}
vec3 shorter(vec3 a,vec3 b) {return dot(a,a)<dot(b,b)?a:b;}
void main(){
    vec3 p=unproject(uv);
    float dist=length(p-eye);
    contactDepth=vec2(0.,dist);
    if(texture(depths,uv).r>=.9999999) return;
    vec2 pixel=1./vec2(textureSize(depths,0));
    vec2 x=vec2(pixel.x,0.),y=vec2(0.,pixel.y);
    vec3 dx=shorter(unproject(uv+x)-p,p-unproject(uv-x));
    vec3 dy=shorter(unproject(uv+y)-p,p-unproject(uv-y));
    vec3 n=cross(dx,dy);
    if(dot(n,n)<1.e-15) return;
    n=normalize(n);
    float span=focal<0.?-focal:focal/max(1.,dist);
    float radius=clamp(span*1.43,3.8,54.);
    float angle=6.283185*fract(52.982*fract(dot(gl_FragCoord.xy,vec2(.06711,.00584))));
    vec2 dir=vec2(cos(angle),sin(angle));
    const mat2 rot=mat2(-.7373689,.6754903,-.6754903,-.7373689);
    float result=0.;
    float eps=mix(.004,.028,smoothstep(50.,200.,dist));
    for(int i=0;i<18;i++){
        float t=(float(i)+.84)/18.;
        float r=1.+radius*(.62*t+2.61*t*t*t*t);
        vec2 at=uv+dir*pixel*r;
        dir=rot*dir;
        if(any(lessThan(at,vec2(0)))||any(greaterThan(at,vec2(1)))) continue;
        vec3 v=unproject(at)-p;
        float len=max(.0001,length(v));
        float occl=max(0.,(dot(v,n)-eps)/len-.085);
        float attenuation=1.-smoothstep(.22,1.63+4.86*t*t,len);
        result+=occl*attenuation;
    }
    contactDepth.x=1.-exp(-result*.219);
}
)GLSL";
inline const std::string postShader=atmosphere+R"GLSL(
in vec2 uv;
out vec4 outColor;
uniform sampler2D sceneColor, depths, contact;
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
        // Depth-aware reconstruction suppresses the grain of individual AO
        // samples without bleeding over silhouettes or small window mullions.
        vec2 c=texture(contact,uv).rg;
        vec2 pixel=1./vec2(textureSize(contact,0));
        float acc=c.x*2.2, weight=2.2;
        float tolerance=.019+c.y*.0034;
        const vec2 taps[12]=vec2[12](vec2(1,0),vec2(-1,0),vec2(0,1),vec2(0,-1),
          vec2(1,1),vec2(-1,-1),vec2(1,-1),vec2(-1,1),
          vec2(-2,0),vec2(2,0),vec2(0,-2),vec2(0,2));
        for(int i=0;i<12;i++){
            vec2 other=texture(contact,uv+pixel*taps[i]).rg;
            float delta=(other.y-c.y)/tolerance;
            float w=(i<4?1.52:i<8?1.:.58)/(1.+delta*delta);
            acc+=other.x*w;
            weight+=w;
        }
        rgb*=1.-min(.64,acc/weight*.91)*vec3(.94,.98,1.);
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
    float vignette=1.-.205*dot(uv-.5,uv-.5);
    // A small diffuse toe preserves the aggregate in deep tree shade.
    rgb+=.0048*daylight()*vec3(.94,1.,1.06);
    vec3 mapped=tonemap(rgb*(plan?.98:.814+.716*night())*vignette);
    float luma=dot(mapped,vec3(.228,.685,.087));
    mapped=mix(mapped,vec3(luma),.052);
    mapped*=mix(vec3(.957,1.,1.031),vec3(1.022,1.008,.986),smoothstep(.11,.71,luma));
    float dither=textureLod(grain,gl_FragCoord.xy/256.,0.).r-.5;
    outColor=vec4(pow(mapped,vec3(1./2.2))+dither/255.,1.);
}
)GLSL";
}
