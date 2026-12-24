#pragma once
// Drawing for the two displays: pale grid, raised tiles, mint corners, charcoal type.
namespace lcd {
// Dark mode: one switch, set by the window before it draws.
inline bool night=false;
inline Colour ink(0xff25344a),teal(0xff0a7f66);
const Colour mint(0xff27d7ac);
inline void setNight(bool on){night=on;ink=Colour(on?0xffe8eef6:0xff25344a);teal=Colour(on?0xff4fe3c1:0xff0a7f66);}
// A light grey from the day screens, turned over for the night ones.
inline Colour sh(unsigned argb){
    const Colour c(argb);
    if(!night) return c;
    return Colour::fromHSV(.60f,.24f,jlimit(.12f,.92f,.17f+(1-c.getBrightness())*.95f),c.getFloatAlpha());
}
inline Colour colour(int i){
    static const unsigned colors[]={0xff22a7d6,0xfff0a21e,0xff36b37e,0xffef7660};   // cyan, amber, green, coral
    return Colour(colors[i&3]);
}
struct FontHolder{Typeface::Ptr face=Typeface::createSystemTypefaceFor(BinaryData::Nunito_ttf,BinaryData::Nunito_ttfSize);};
inline Font font(float size){
    SharedResourcePointer<FontHolder> holder;
    Font f(holder->face);
    f.setHeight(size*1.2f);
    return f;
}
inline void type(Graphics& g,const String& str,Rectangle<float> box,float size,Colour col=ink,int align=Justification::centred){
    g.setFont(font(size));
    g.setColour(night?Colours::black.withAlpha(.45f):Colours::white.withAlpha(.8f));
    g.drawText(str,box.translated(0,night?-1.2f:1.6f),align,true);
    g.setColour(col);
    g.drawText(str,box,align,true);
}
inline void corners(Graphics& g,Rectangle<float> r,float alpha){
    g.setColour(mint.withAlpha(alpha));
    for(int i:{-1,1}) for(int j:{-1,1}){
        const float x=i<0?r.getX():r.getRight(),y=j<0?r.getY():r.getBottom();
        Path c;
        c.startNewSubPath(x-i*25,y);
        c.lineTo(x-i*13,y);c.quadraticTo(x,y,x,y-j*13);c.lineTo(x,y-j*25);
        g.strokePath(c,PathStrokeType(5.5f,PathStrokeType::curved,PathStrokeType::rounded));
    }
}
inline void tile(Graphics& g,Rectangle<float> r,float corner=15,bool down=false){
    if(!down) for(int i=3;i>0;--i){
        g.setColour(Colour(night?0x30000000:0x12203248));
        g.fillRoundedRectangle(r.expanded(i*1.1f,i*.7f).translated(0,1.5f+i*1.2f),corner+i);
    }
    g.setGradientFill(ColourGradient(night?Colour(down?0xff171c25:0xff323b49):down?Colour(0xffe6ebf0):Colours::white,0,r.getY(),night?Colour(down?0xff1e242e:0xff262d38):down?Colour(0xfff4f7fa):Colour(0xffe9edf2),0,r.getBottom(),false));
    g.fillRoundedRectangle(r,corner);
    g.setColour(Colour(night?0xff10141b:0xffc6cfd9)); g.drawRoundedRectangle(r.reduced(.6f),corner,1.3f);
    if(!down){g.setColour(Colours::white.withAlpha(night?.10f:1.f));g.drawRoundedRectangle(r.reduced(2.2f),corner-2,1.6f);}
}
enum Icon{sliders,bolt,wave,window,power,shield,steps,note,layers,die,sample,folder,gear,lock,play};
// A small coloured badge with a white symbol, s units square.
inline void badge(Graphics& g,Rectangle<float> r,int which,Colour col){
    const float s=r.getWidth()/36.f,x=r.getX(),y=r.getY();
    g.setGradientFill(ColourGradient(col.brighter(.18f),0,y,col.darker(.08f),0,r.getBottom(),false));
    g.fillRoundedRectangle(r,8*s);
    Path p;
    auto at=[&](float u,float v){return juce::Point<float>(x+u*s,y+v*s);};
    auto line=[&](std::initializer_list<juce::Point<float>> q){bool f=true;for(auto a:q){if(f) p.startNewSubPath(a);else p.lineTo(a);f=false;}};
    const PathStrokeType pen(2.7f*s,PathStrokeType::curved,PathStrokeType::rounded);
    g.setColour(Colours::white);
    if(which==sliders){for(int i=0;i<3;++i){const float u=10.f+i*8,v=i==1?13.f:22.f;line({at(u,8),at(u,28)});g.fillRoundedRectangle(Rectangle<float>(7.5f*s,5*s).withCentre(at(u,v)),2*s);}g.strokePath(p,PathStrokeType(2*s));return;}
    if(which==bolt){line({at(20,6),at(10,20),at(17,20),at(15,30),at(26,15),at(19,15)});p.closeSubPath();g.fillPath(p);return;}
    if(which==wave) line({at(6,18),at(11,18),at(14,9),at(19,27),at(23,14),at(26,18),at(30,18)});
    if(which==window){p.addRoundedRectangle(x+8*s,y+9*s,20*s,18*s,3*s);line({at(8,15),at(28,15)});}
    if(which==power){p.addCentredArc(x+18*s,y+19*s,9*s,9*s,0,.65f,MathConstants<float>::twoPi-.65f,true);line({at(18,7),at(18,18)});}
    if(which==shield){line({at(18,7),at(27,11),at(26,21),at(18,29),at(10,21),at(9,11)});p.closeSubPath();}
    if(which==steps) line({at(7,27),at(13,27),at(13,20),at(20,20),at(20,13),at(28,13)});
    if(which==note){p.addEllipse(x+9*s,y+22*s,7*s,6*s);line({at(16,25),at(16,8),at(26,11)});}
    if(which==die){p.addRoundedRectangle(x+8*s,y+8*s,20*s,20*s,4*s);for(auto d:{at(13.5f,13.5f),at(22.5f,22.5f),at(18,18),at(22.5f,13.5f),at(13.5f,22.5f)}) g.fillEllipse(Rectangle<float>(3.6f*s,3.6f*s).withCentre(d));}
    if(which==sample){const float v[]={6,14,22,11,17,7};for(int i=0;i<6;++i) line({at(7.f+i*4.4f,18-v[i]*.5f),at(7.f+i*4.4f,18+v[i]*.5f)});}
    if(which==folder){line({at(7,11),at(15,11),at(18,14),at(29,14),at(29,27),at(7,27)});p.closeSubPath();}
    if(which==gear){p.addEllipse(x+12*s,y+12*s,12*s,12*s);for(int i=0;i<8;++i){const float a=.785f*i;line({at(18+9*std::cos(a),18+9*std::sin(a)),at(18+12*std::cos(a),18+12*std::sin(a))});}}
    if(which==lock){p.addRoundedRectangle(x+10*s,y+17*s,16*s,11*s,2.5f*s);p.startNewSubPath(at(13,17));p.cubicTo(at(13,6),at(23,6),at(23,17));}
    if(which==play){line({at(13,9),at(27,18),at(13,27)});p.closeSubPath();}
    if(which==layers){line({at(18,8),at(29,14),at(18,20),at(7,14)});p.closeSubPath();line({at(7,20),at(18,26),at(29,20)});}
    g.strokePath(p,pen);
}
}
