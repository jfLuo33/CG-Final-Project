// A ring sweep with parallel-transported sections. This keeps bark UVs
// continuous around an elbow, even when the limb is nearly horizontal.
struct Knot { vec3 p; float r; };
void bough(std::initializer_list<Knot> nodes,int segments,float phase) {
    std::array<Vertex,17> prev{},cur{};
    auto first=nodes.begin();
    vec3 across(1,0,0);
    float height=0;
    for(auto k=first;k!=nodes.end();++k) {
        vec3 axis(0);
        if(k>first) {
            axis+=glm::normalize(k->p-(k-1)->p);
            height+=glm::distance(k->p,(k-1)->p);
        }
        if(k+1!=nodes.end()) axis+=glm::normalize((k+1)->p-k->p);
        axis=glm::normalize(axis);
        if(std::abs(glm::dot(axis,across))>.985f) across=vec3(0,0,1);
        auto minor=glm::normalize(glm::cross(axis,across));
        across=glm::cross(minor,axis);
        for(int i=0;i<=segments;++i) {
            float t=float(i)/segments,a=2.f*pi*t;
            vec3 n=across*cosf(a)+minor*sinf(a);
            float fluting=1+.112f*cosf(5*a+.3f*height+phase)+.061f*sinf(3*a+phase);
            float barkTone=.86f+.12f*cosf(4*a+phase);
            cur[i]={k->p+k->r*n*fluting,n,vec3(barkTone,.9f,.8f),{t+phase,height*.453f},Bark};
            if(i>0 && k!=first)
                data.insert(data.end(),{prev[i-1],prev[i],cur[i],prev[i-1],cur[i],cur[i-1]});
        }
        prev=cur;
    }
}
// Mature broadleaf trees along photographed walks. Forks start at different
// levels, with smaller sprays growing from an individual branch tip.
void spreadingTree(vec2 p,float h,float phi,vec3 tint,bool grove) {
    float radius=h*(grove?.0285f:.021f);
    vec2 lean=direction(phi)*h*.044f;
    vec3 base=xyz(p,-.056f),calf=xyz(p+lean*.12f,h*.082f);
    vec3 stem=xyz(p+lean*.89f,h*.223f);
    vec3 fork=xyz(p+lean+side(lean)*.4f,h*(.329f+.034f*cosf(phi)));
    vec3 apex=xyz(p+side(lean)*1.67f,h*.624f);
    bough({{base,1.58f*radius},{calf,1.09f*radius},{stem,.91f*radius},
           {fork,.851f*radius},{glm::mix(fork,apex,.54f)+xyz(lean*.51f,0),radius*.61f},
           {apex,radius*.23f}},13,phi);
    for(int i=0;i<7;++i) {
        vec2 dir=direction(phi+2.39f*i);
        float wide=radius*(2.63f+.834f*sinf(i*7.2f+phi));
        bough({{glm::mix(calf,stem,.133f)+xyz(dir*radius*.34f,0),.47f*radius},
               {xyz(p+dir*radius*1.209f,.24f),.54f*radius},
               {xyz(p+dir*wide+side(dir)*.106f,.081f),.211f*radius},
               {xyz(p+dir*wide*1.55f,-.049f),.057f*radius}},6,i*1.237f);
    }
    float wide=.93f+.13f*cosf(phi*4.91f);
    for(int j=0;j<8;++j) {
        float a=phi+2.4f*j+.195f*sinf(j*3.42f+phi);
        vec2 axis=direction(a),tan=side(axis);
        float power=j/7.f,hang=cosf(13.2f*a),spread=wide*(1.f-.46f*power);
        vec3 start=j<3?glm::mix(stem,fork,.28f+.35f*j):glm::mix(fork,apex,.94f*(j-2)/5.f);
        vec3 joint=start+xyz(h*(axis*.126f+tan*hang*.037f),h*(.092f+.037f*hang));
        vec3 knee=xyz(p+h*axis*(.273f*spread),h*(.414f+.062f*hang+.345f*power));
        vec3 end=knee+xyz(h*(axis*(.091f*spread)-tan*.039f*hang),h*(.123f-.038f*hang));
        float r=radius*(.54f-.231f*power);
        bough({{start,r},{joint,r*.75f},{knee,r*.452f},{end,r*.113f}},8,a);
        // Each fork spreads into a shallow, uneven dome. Split the underside
        // into small sprays, so no leaf cluster stretches across the whole tree.
        for(int k=-1;k<=1;++k) {
            vec2 lateral=glm::normalize(axis+tan*(1.71f*k+.28f*hang));
            float mix=.64f+.22f*cosf(a*2.364f+k);
            vec3 elbow=k==0?knee:glm::mix(joint,knee,mix);
            vec3 lower=elbow+xyz(lateral*h*(.097f+.035f*hang),h*(.054f+.03f*k));
            vec3 tip=k==0?end:lower+xyz((lateral*.087f+axis*.022f)*h,h*(.081f+.052f*sinf(a*3.f+k)));
            if(k) bough({{elbow,r*.477f},{lower,r*.246f},{tip,r*.072f}},5,2.f*a+k);
            float lift=.19f+.092f*sinf(3.73f*a+k);
            for(int l=0;l<5;++l) {
                float seed=phi*4.45f+j*7.171f+k*3.47f+l*2.39f;
                vec2 d=direction(seed);
                float scale=.165f+.055f*cosf(seed*2.44f);
                if(l==0) scale=.27f;
                float elev=l==0?.147f:scale*(.51f+.31f*sin(seed*2.83f));
                vec3 crown=tip+xyz(d*(h*.039f),h*(l==0?-.034f:.04f*cosf(4.57f*seed)));
                vec3 col=tint*(.671f+power*.177f+.131f*sinf(seed*5.1f)+lift);
                if(l==4) col*=vec3(1.09f,1.026f,.884f);
                branch(crown,side(d),scale*h,elev*h,col,-h*(.085f+.069f*cosf(seed+.7f)));
            }
            if(k && j<4) {
                auto root=glm::mix(lower,tip,.74f);
                auto twig=root+xyz(lateral*.91f,-.31f);
                limb(root,twig,.025f,.011f,4);
                branch(twig,side(lateral),1.61f,.41f,tint*.815f,-1.14f);
                for(int i=0;i<7;++i) {
                    vec2 d=direction(a*5.f+i*2.399f);
                    vec3 q=twig+xyz(lateral*(i*.073f),.012f);
                    vec3 leaf=glm::mix(vec3(.162f,.312f,.133f),vec3(.314f,.484f,.174f),.53f+.422f*sinf(i*3.64f+a));
                    blade(q,q+xyz(d*.212f,-.084f+.072f*sinf(i+a)),xyz(side(d)*.055f,0),leaf);
                }
            }
        }
        if(grove && j<3) {
            // Fine aerial roots remain clustered beneath low forks.
            for(int k=0;k<4;++k) {
                vec3 q=glm::mix(joint,knee,.132f+.103f*k);
                vec3 drift=xyz(axis*.047f,-(.48f+.6f*cosf(a*4.1f+k)+.47f*k));
                limb(q,q+drift,.018f,.006f,4,Bark);
            }
        }
        branch(joint,axis,h*.244f,h*.194f,tint*.75f,h*.104f);
    }
    for(int i=0;i<9;++i) {
        vec2 d=direction(phi+2.4f*i);
        branch(apex+xyz(d*h*.079f,h*.045f*sinf(i*3.2f)),side(d),.267f*h,.217f*h,tint*.88f,-.1f*h);
    }
}
