// d097, 00:26-00:49: the gate is to the right of the north forecourt.
// The exact setbacks of the entrance and work site remain approximate.
// Keep every permanent obstacle outside the marked carriageway.
void northThreshold() {
    vec2 a=mapPoint(1395,978),b=mapPoint(1427,964),u=glm::normalize(b-a),n=side(u);
    auto at=[&](float x,float z){return b+u*x+n*z;};
    vec3 amber{.98f,.76f,.333f}, milk{.94f,.94f,.89f}, red{.585f,.174f,.127f};
    float span=glm::distance(a,b);
    for(float s:{-1.f,1.f}) {
        rect(at(-span*.5f-3.5f,s*.167f),u,span-7,.103f,.124f,amber);
        rect(at(-span*.5f-4,s*5.33f),u,span-8,.117f,.122f,milk);
        rect(at(-34,s*8.63f),u,31,2.91f,.068f,terracotta,Herringbone);
        rect(at(-34,s*8.67f),u,30,.31f,.081f,amber);
        for(int i=0;i<8;++i) rect(at(-37+i*1.15f,s*6.12f),u,.062f,1.54f,.11f,milk);
        parkedScooters(at(-33.1f,s*6.45f),u*s,7,.089f);
        for(float x:{-43.f,-42.f,-41.f}) rect(at(x,s*2.69f),u,.238f,4.93f,.127f,amber);
    }
    // Left turn marking, at the last clear approach to the junction.
    vec2 p=at(-17,2.71f);
    rect(p,u,4.18f,.249f,.123f,milk);
    rect(p+u*1.988f-n*.417f,u,.239f,1.052f,.126f,milk);
    tri(xyz(p+u*1.988f-n*1.91f,.127f),xyz(p+u*1.445f-n*.914f,.127f),xyz(p+u*2.53f-n*.914f,.127f),milk);
    // The existing rounded storefront across the road was being refurbished.
    // Align the temporary screens with the glass, below its permanent fascia.
    vec2 shop=at(-20.6f,-9.32f),rail=glm::normalize(u+.237f*n),outward=side(rail);
    for(int j=-2;j<=2;++j) {
        vec2 q=shop+rail*(1.58f*j);
        box(q,rail,1.555f,.081f,.18f,2.31f,{.68f,.766f,.742f},Steel);
        box(q-rail*.78f,rail,.061f,.127f,.08f,2.383f,alloy,Steel);
        box(q+outward*.049f,rail,1.549f,.026f,.396f,.46f,sea);
        box(q+outward*.049f,rail,1.549f,.026f,2.14f,2.187f,sea);
    }
    box(shop+rail*3.95f,rail,.061f,.127f,.08f,2.383f,alloy,Steel);
    sign(shop+outward*.139f,rail,1.26f,"装修施工",.246f,sea,china);
    for(int j=-1;j<=1;++j) {
        vec2 q=shop+outward*.52f+rail*(j*3.03f);
        box(q,rail,.36f,.36f,.081f,.147f,rubber);
        for(int k=0;k<5;++k)
            limb(xyz(q,.147f+.115f*k),xyz(q,.262f+.115f*k),
                 .148f-.021f*k,.127f-.021f*k,8,Plain,k%2?milk:red);
    }
    // Gate apron, folding steel barrier and the pitched dark-green pedestrian shelter.
    rect(at(13.5f,0),u,16.3f,11,.092f,stone,Paving);
    rect(at(14.f,8.59f),u,7.9f,6.48f,.076f,terracotta,Herringbone);
    for(int k=-4;k<=4;++k) rect(at(9.17f,k*1.08f),u,2.19f,.52f,.107f,milk);
    for(float s:{-1.f,1.f}) {
        float z=s*6.36f;
        box(at(16,z),n,2.93f,1.16f,.014f,2.19f,red,StripTile);
        box(at(16,z),n,3.01f,1.23f,2.19f,2.318f,stone,Plaster);
        box(at(16,s*4.93f),n,.82f,1.43f,.04f,2.977f,red,StripTile);
        box(at(16,s*4.93f),n,.94f,1.54f,2.965f,3.124f,china);
    }
    box(at(16,-8.44f),n,2.77f,3.28f,0,2.989f,red,StripTile);
    box(at(16,-8.44f),n,3.18f,3.66f,2.97f,3.195f,china);
    glass(at(14.33f,-8.44f),n,2.41f,1.09f,2.57f,3,1);
    frameGrid(at(14.32f,-8.44f),n,2.41f,1.09f,2.57f,3,1);
    for(int i=0;i<=19;++i) {
        float z=-4.495f+i*.473f;
        tube(xyz(at(15.63f,z),.181f),xyz(at(15.63f,z),1.87f),.043f);
        if(i==19) continue;
        for(float h:{.342f,1.023f})
            for(float t:{0.f,1.f})
                tube(xyz(at(15.59f,z),h+.663f*t),xyz(at(15.59f,z+.473f),h+.663f*(1-t)),.022f);
        box(at(15.59f,z),u,.207f,.121f,.07f,.237f,rubber);
    }
    vec2 c=at(13.57f,8.74f);
    for(float s:{-1.f,1.f}) {
        for(float t:{-1.f,1.f}) box(c+u*s*2.3f+n*t*2.16f,u,.09f,.09f,0,2.77f,sea,Steel);
        vec2 e=c+n*(2.58f*s);
        quad(xyz(e-u*2.75f,2.74f),xyz(e+u*2.75f,2.74f),xyz(c+u*2.75f,3.67f),xyz(c-u*2.75f,3.67f),sea);
        box(e,u,5.5f,.12f,2.48f,2.75f,sea);
        vec2 g=c+u*(s*2.75f);
        tri(xyz(g-n*2.58f,2.74f),xyz(g+n*2.58f,2.74f),xyz(g,3.67f),sea);
    }
    sign(c-u*2.77f,n,2.79f,"人行通道",.28f,sea,china);
    for(int i=-1;i<=1;++i) {
        box(c+n*(i*1.61f),u,2.11f,.36f,.035f,1.027f,alloy,Steel);
        box(c+n*(i*1.61f),u,2.13f,.37f,1.027f,1.083f,enamel);
        vec2 reader=c+n*(i*1.61f)-u*.84f;
        box(reader,u,.306f,.271f,1.081f,1.134f,rubber);
        box(reader,u,.204f,.182f,1.134f,1.14f,sea);
        box(reader-u*.158f,n,.132f,.017f,1.094f,1.123f,{.27f,.9f,.58f});
    }
    // Temporary silver hoarding and the red-edged site office visible beyond
    // the roadside trees. Keep the through lane on the right unobstructed.
    vec3 zinc{.745f,.772f,.782f};
    vec2 screen=at(22.5f,-6.9f);
    box(screen,n,12.6f,.106f,.04f,2.376f,zinc,Steel);
    box(screen,n,12.76f,.227f,2.376f,2.469f,milk);
    for(int j=-21;j<=21;++j) {
        vec2 q=screen+n*(.3f*j)-u*.069f;
        box(q,n,j%7==0?.081f:.03f,.055f,.082f,2.376f,alloy,Steel);
        if(j%7==0) box(q,n,.233f,.31f,.025f,.313f,stone);
    }
    vec2 cabin=at(27.3f,-6.6f);
    box(cabin,n,9.17f,4.8f,.061f,4.71f,milk,Plaster);
    box(cabin,n,9.52f,5.17f,4.675f,4.916f,red,Steel);
    for(int j=-1;j<=1;++j) {
        vec2 q=cabin+n*(j*2.97f)-u*2.42f;
        glass(q,n,1.626f,2.99f,4.07f,3,1);
        frameGrid(q,n,1.626f,2.99f,4.07f,3,1,.041f);
    }
}
