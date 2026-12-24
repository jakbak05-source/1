#pragma once
namespace finishArt {
struct Finish{const char* name; unsigned body,ink;};
// Ink is the colour of the printed lettering, picked to stay readable on each body.
inline constexpr Finish finishes[]={
    {"Pearl White",0xfff3f5fa,0xff6d7686},{"Blush Pink",0xfff4b3c2,0xff8a4458},
    {"Emerald",0xff0f8a68,0xffd9fff0},{"Cobalt Blue",0xff1b6cf0,0xffe4f0ff},
    {"Sunflower",0xffffc02e,0xff7a4c00},{"Ruby Red",0xffd9293a,0xffffe3e3},
    {"Silver",0xffb9bec9,0xff3f4754},{"Graphite",0xff3d424d,0xffd5dbe6}};
inline constexpr int count=8;
// Shell.png channels: red = shading (128 is the flat body), green = highlights,
// blue = printed lettering, alpha = clean outline.
inline Image makeShell(int index){
    auto src=ImageCache::getFromMemory(BinaryData::Shell_png,BinaryData::Shell_pngSize).convertedToFormat(Image::ARGB);
    const int w=src.getWidth(),h=src.getHeight();
    Image out(Image::ARGB,w,h,true);
    Image::BitmapData in(src,Image::BitmapData::readOnly);
    Image::BitmapData dest(out,Image::BitmapData::writeOnly);
    const Colour body(finishes[index].body),ink(finishes[index].ink);
    const float b[]={body.getFloatRed(),body.getFloatGreen(),body.getFloatBlue()};
    const float k[]={ink.getFloatRed(),ink.getFloatGreen(),ink.getFloatBlue()};
    // Lift edges a little on dark bodies so the buttons keep their shape.
    const float dark=jlimit(0.f,1.f,1.f-body.getPerceivedBrightness()*1.6f);
    for(int y=0;y<h;++y) for(int x=0;x<w;++x){
        auto* px=reinterpret_cast<PixelARGB*>(in.getPixelPointer(x,y));
        const int a=px->getAlpha();
        if(a==0) continue;
        PixelARGB p=*px;
        p.unpremultiply();
        const float shade=p.getRed()/128.f,shine=p.getGreen()/255.f,print=p.getBlue()/255.f;
        uint8 c[3];
        for(int i=0;i<3;++i){
            float v=shade<1.f?b[i]*shade:b[i]+(1.f-b[i])*(shade-1.f)*(.55f-.25f*dark);
            v+=(1.f-v)*shine*(.75f-.35f*dark);
            v+=dark*.10f*jmax(0.f,1.f-shade);
            v+=(k[i]-v)*print;
            c[i]=(uint8)jlimit(0,255,roundToInt(v*255.f));
        }
        PixelARGB q((uint8)a,c[0],c[1],c[2]);
        q.premultiply();
        reinterpret_cast<PixelARGB*>(dest.getPixelPointer(x,y))->set(q);
    }
    return out;
}
}
