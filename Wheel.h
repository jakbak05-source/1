#pragma once
// A colour wheel with a brightness bar and a hex code, for painting the console.
namespace wheel {
constexpr unsigned firstColour=0xffff6a3d;
// Reads "#F60", "ff6600" and so on.
inline bool parse(juce::String s,juce::Colour& out){
    s=s.trim().trimCharactersAtStart("#").toUpperCase();
    if(!s.containsOnly("0123456789ABCDEF")) return false;
    if(s.length()==3) s=s.substring(0,1)+s.substring(0,1)+s.substring(1,2)+s.substring(1,2)+s.substring(2,3)+s.substring(2,3);
    if(s.length()!=6) return false;
    out=juce::Colour(0xff000000u|(juce::uint32)s.getHexValue32());
    return true;
}
inline juce::String hexOf(juce::Colour c){return "#"+c.toDisplayString(false).toUpperCase();}
inline float light(juce::Colour c){return .30f*c.getFloatRed()+.59f*c.getFloatGreen()+.11f*c.getFloatBlue();}
// The little rainbow ball that stands for "your own colour".
inline void rainbow(juce::Graphics& g,juce::Rectangle<float> d){
    juce::Graphics::ScopedSaveState keep(g);
    juce::Path round;round.addEllipse(d);g.reduceClipRegion(round);
    for(int i=0;i<24;++i){
        const float a=(float)i*juce::MathConstants<float>::twoPi/24;
        juce::Path p;p.addPieSegment(d.expanded(2),a,a+.29f,0);
        g.setColour(juce::Colour::fromHSV((float)i/24,.78f,1,1));g.fillPath(p);
    }
    g.setGradientFill(juce::ColourGradient(juce::Colours::white.withAlpha(.85f),d.getCentreX(),d.getCentreY(),juce::Colours::white.withAlpha(0.f),d.getX(),d.getCentreY(),true));
    g.fillRect(d);
}
class Wheel final:public juce::Component {
public:
    std::function<void(juce::Colour)> changed;   // while dragging too
    std::function<void()> settled;               // once the mouse is up or a code is entered
    std::function<juce::Font(float)> font;
    juce::Colour text{juce::Colours::white},line{0x60ffffff};
    juce::TextEditor hex;
    Wheel(){
        addAndMakeVisible(hex);
        hex.setInputRestrictions(7,"0123456789abcdefABCDEF#");
        hex.setSelectAllWhenFocused(true);
        hex.setTitle("Hex color code");
        hex.onTextChange=[this]{juce::Colour c;if(hex.getText().trimCharactersAtStart("#").length()==6&&parse(hex.getText(),c)) take(c);};
        hex.onReturnKey=[this]{juce::Colour c;if(parse(hex.getText(),c)) take(c);write();giveAwayKeyboardFocus();};
        hex.onFocusLost=[this]{write();};
        hex.onEscapeKey=[this]{write();giveAwayKeyboardFocus();};
        setMouseCursor(juce::MouseCursor::CrosshairCursor);
    }
    void style(juce::Colour words,juce::Colour edge,juce::Colour field,juce::Colour focus,float size){
        text=words;line=edge;
        hex.setColour(juce::TextEditor::backgroundColourId,field);
        hex.setColour(juce::TextEditor::textColourId,words);
        hex.setColour(juce::TextEditor::outlineColourId,edge);
        hex.setColour(juce::TextEditor::focusedOutlineColourId,focus);
        hex.setColour(juce::TextEditor::highlightColourId,focus.withAlpha(.35f));
        hex.setColour(juce::TextEditor::highlightedTextColourId,words);
        if(font) hex.applyFontToAllText(font(size));
        hex.applyColourToAllText(words);
        repaint();
    }
    void set(juce::Colour c){
        if(c==colour()&&hex.getText().isNotEmpty()) return;
        float h,s,v;c.getHSB(h,s,v);
        if(s>0&&v>0) hue=h;
        if(v>0) sat=s;
        val=v;exact=c;write();repaint();
    }
    juce::Colour colour() const{return exact;}
    void resized() override{
        const auto side=column();
        hex.setBounds(side.getX(),side.getY()+getHeight()/2+34,side.getWidth(),42);
        hex.setIndents(12,6);
        disc=juce::Image();
    }
    void paint(juce::Graphics& g) override{
        const auto d=round();
        if(disc.isNull()){
            const int n=juce::jmax(8,juce::roundToInt(d.getWidth()*1.5f));
            disc=juce::Image(juce::Image::ARGB,n,n,true);
            juce::Image::BitmapData px(disc,juce::Image::BitmapData::writeOnly);
            const float R=(float)n*.5f;
            for(int y=0;y<n;++y) for(int x=0;x<n;++x){
                const float dx=(float)x+.5f-R,dy=(float)y+.5f-R,r=std::sqrt(dx*dx+dy*dy),a=juce::jlimit(0.f,1.f,R-r);
                if(a>0) px.setPixelColour(x,y,juce::Colour::fromHSV(turn(dx,dy),juce::jmin(1.f,r/(R-1)),1,1).withAlpha(a));
            }
        }
        g.setImageResamplingQuality(juce::Graphics::highResamplingQuality);
        g.setOpacity(1);
        g.drawImage(disc,d);
        g.setColour(juce::Colours::black.withAlpha((1-val)*.55f));g.fillEllipse(d);
        g.setColour(line);g.drawEllipse(d,1.4f);
        const float a=hue*juce::MathConstants<float>::twoPi,r=sat*(d.getWidth()*.5f-1);
        knob(g,d.getCentre()+juce::Point<float>(std::cos(a)*r,-std::sin(a)*r),colour());
        const auto b=bar();
        g.setGradientFill(juce::ColourGradient(juce::Colour::fromHSV(hue,sat,1,1),0,b.getY(),juce::Colours::black,0,b.getBottom(),false));
        g.fillRoundedRectangle(b,b.getWidth()*.5f);
        g.setColour(line);g.drawRoundedRectangle(b,b.getWidth()*.5f,1.4f);
        knob(g,{b.getCentreX(),b.getBottom()-val*b.getHeight()},colour());
        auto side=column().toFloat();
        const auto swatch=side.withHeight((float)getHeight()*.5f-14);
        g.setGradientFill(juce::ColourGradient(colour().brighter(.10f),0,swatch.getY(),colour().darker(.10f),0,swatch.getBottom(),false));
        g.fillRoundedRectangle(swatch,12);
        g.setColour(line);g.drawRoundedRectangle(swatch,12,1.4f);
        if(font) g.setFont(font(20));
        g.setColour(text);
        g.drawText("Hex code",side.withY((float)getHeight()*.5f+2).withHeight(28),juce::Justification::centredLeft,false);
    }
    void mouseDown(const juce::MouseEvent& e) override{
        giveAwayKeyboardFocus();
        onBar=bar().expanded(9,12).contains(e.position);
        dragging=onBar||round().expanded(8).contains(e.position);
        mouseDrag(e);
    }
    void mouseDrag(const juce::MouseEvent& e) override{
        if(!dragging) return;
        if(onBar) val=juce::jlimit(0.f,1.f,(bar().getBottom()-e.position.y)/bar().getHeight());
        else{
            const auto o=e.position-round().getCentre();
            hue=turn(o.x,o.y);sat=juce::jmin(1.f,o.getDistanceFromOrigin()/(round().getWidth()*.5f-1));
            if(val<.05f) val=1;   // choosing a hue on black would show nothing
        }
        exact=juce::Colour::fromHSV(hue,sat,val,1);
        write();repaint();
        if(changed) changed(exact);
    }
    void mouseUp(const juce::MouseEvent&) override{if(dragging){dragging=false;if(settled) settled();}}
    bool busy() const{return dragging;}
private:
    static float turn(float x,float y){const float a=std::atan2(-y,x)/juce::MathConstants<float>::twoPi;return a<0?a+1:a;}
    juce::Rectangle<float> round() const{return juce::Rectangle<float>(0,0,(float)getHeight(),(float)getHeight()).reduced(10);}
    juce::Rectangle<float> bar() const{return {(float)getHeight()+16,14,24,(float)getHeight()-28};}
    juce::Rectangle<int> column() const{const int x=getHeight()+70;return {x,10,getWidth()-x-10,getHeight()-20};}
    static void knob(juce::Graphics& g,juce::Point<float> c,juce::Colour fill){
        const auto r=juce::Rectangle<float>(20,20).withCentre(c);
        g.setColour(juce::Colours::black.withAlpha(.35f));g.fillEllipse(r.translated(0,1.5f).expanded(1.5f));
        g.setColour(fill);g.fillEllipse(r);
        g.setColour(juce::Colours::white);g.drawEllipse(r,3);
    }
    void take(juce::Colour c){
        float h,s,v;c.getHSB(h,s,v);if(s>0&&v>0) hue=h;if(v>0) sat=s;val=v;exact=c;repaint();
        if(changed) changed(c);
        if(settled) settled();
    }
    void write(){hex.setText(hexOf(exact),false);}
    float hue=0,sat=0,val=1;
    juce::Colour exact{juce::Colours::white};
    juce::Image disc;
    bool dragging=false,onBar=false;
};
}
