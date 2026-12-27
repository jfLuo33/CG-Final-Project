// Recessed strips have their own small kerb. The site paths and gutter
// lines stay outside the door openings, including all shopfronts.
void plantingBed(vec2 p,vec2 u,float length,unsigned seed,bool close) {
    vec2 n=side(u);
    const vec3 stoneGrey{.548f,.537f,.487f}, soil{.245f,.215f,.179f};
    box(p,u,length+.245f,1.479f,.008f,.174f,stoneGrey,Plaster);
    rect(p,u,length,1.218f,.176f,soil);
    if(close) for(float t:{-1.f,1.f}) {
        box(p+t*n*.671f,u,length+.204f,.143f,.167f,.212f,stone,Plaster);
        box(p+t*u*(length*.5f+.058f),u,.117f,1.234f,.171f,.211f,stone,Plaster);
    }
    int count=std::max(2,int(length/.69f));
    float phase=float(seed%127);
    for(int j=0;j<count;++j) {
        float a=2.329f*j+phase;
        vec2 c=p+u*(length*((j+.5f)/count-.5f))+n*(.105f*cosf(2.3f*a));
        auto leaf=glm::mix(vec3(.474f,.715f,.356f),vec3(1.204f,1.123f,.476f),.4f+.38f*cosf(a));
        float h=.566f+.23f*cosf(phase)+.067f*cosf(j*1.1f+phase);
        if((seed%7u)==1) {leaf=vec3(1.361f,.64f,.527f); h+=.13f;}
        auto base=xyz(c,.154f);
        for(int k=0;k<(close?5:2);++k) {
            vec2 tangent=direction(a+k*1.579f+.373f*cosf(k*2.48f));
            branch(base+xyz(tangent*.069f,k%2?.127f:.018f),tangent,1.156f,h,leaf,.145f);
        }
        if(close) {
            vec3 twig=xyz(c,.16f);
            tri(twig-xyz(u,.0f)*.021f,twig+xyz(u,.0f)*.021f,twig+xyz(n*.086f,h*.68f),soil);
            if(j%2==0) lilyturf(c+n*.4f,.176f,.246f+.081f*sinf(a),j+int(seed%261u));
            if(j%3==1) lilyturf(c-n*.41f,.176f,.222f+.074f*cosf(a),j);
        }
    }
}
void forecourt(vec2 p,vec2 n,float length,Path& lights) {
    vec2 u=-side(n);
    rect(p+n*(length*.5f),n,length,3.93f,.046f,stone,Paving);
    for(float s:{-1.f,1.f}) {
        vec2 edge=p+u*s*1.952f;
        rect(edge+n*(length*.5f),n,length,.187f,.054f,tint,Plaster);
        for(float x=3.4f;x<length-2.f;x+=8.22f) {
            auto q=edge+n*x+s*u*.406f;
            box(q,n,.322f,.319f,.01f,.091f,stone,Plaster);
            box(q,n,.196f,.209f,.06f,.593f,tint,Steel);
            box(q,n,.168f,.168f,.586f,.746f,china,Lamp);
            box(q,n,.232f,.232f,.746f,.803f,tint,Steel);
            lights.push_back(q);
        }
    }
}
