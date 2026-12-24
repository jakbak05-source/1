#pragma once
#include "Finish.h"
#include <deque>
// Everything on the screen is drawn in one 1080 x 586 space that starts at 358, 110.
namespace panel {
const Colour ink(0xff063a78),deep(0xff04122f),line(0xff86cdee),cyan(0xffc4eeff),white(0xfff4faff),gold(0xffffd25a);
struct FontHolder{Typeface::Ptr face=Typeface::createSystemTypefaceFor(BinaryData::Saira_ttf,BinaryData::Saira_ttfSize);};
inline Font font(float size){
    SharedResourcePointer<FontHolder> holder;
    Font f(holder->face);
    f.setHeight(size);
    return f;
}
inline void text(Graphics& g,const String& s,Rectangle<int> r,float size,int alignment=Justification::centred,Colour c=white){
    g.setFont(font(size*1.12f));
    g.setColour(Colour(0xb0040817).withMultipliedAlpha(c.getFloatAlpha()));
    g.drawText(s,r.translated(0,2),alignment);
    g.setColour(c);
    g.drawText(s,r,alignment);
}
// A raised slab: soft shadow, light from above, bright top edge.
inline void plate(Graphics& g,Rectangle<float> r,float corner,Colour top,Colour bottom,Colour edge,float lift=6){
    for(int i=3;i>0;--i){
        g.setColour(Colour(0x26000208));
        g.fillRoundedRectangle(r.expanded(lift*.28f*i).translated(0,lift*.5f),corner+lift*.28f*i);
    }
    g.setGradientFill(ColourGradient(top,0,r.getY(),bottom,0,r.getBottom(),false));
    g.fillRoundedRectangle(r,corner);
    g.setGradientFill(ColourGradient(white.withAlpha(.38f),0,r.getY(),white.withAlpha(0.f),0,r.getY()+jmin(26.f,r.getHeight()*.5f),false));
    g.drawRoundedRectangle(r.reduced(2.2f),jmax(1.f,corner-2),1.6f);
    g.setColour(edge);
    g.drawRoundedRectangle(r.reduced(.8f),corner,1.7f);
}
// A sunken area: dark at the top where the rim shades it, a lit lower lip.
inline void well(Graphics& g,Rectangle<float> r,float corner){
    g.setColour(white.withAlpha(.16f));
    g.fillRoundedRectangle(r.translated(0,1.6f),corner);
    g.setGradientFill(ColourGradient(Colour(0xff031634),0,r.getY(),Colour(0xff06305f),0,r.getBottom(),false));
    g.fillRoundedRectangle(r,corner);
    g.setColour(Colour(0xff020d22));
    g.drawRoundedRectangle(r.reduced(.7f),corner,1.4f);
}
inline void page(Graphics& g,Rectangle<int> r,const String& title){
    plate(g,r.toFloat().reduced(3),11,Colour(0xff0a5a9f),Colour(0xff073b75),line,7);
    text(g,title,{20,9,300,36},27,Justification::centredLeft);
}
// The original screen's look: a flat navy box with a light outline and a soft glow around it.
inline void retro(Graphics& g,Rectangle<float> r,float corner,Colour fill,Colour edge){
    g.setColour(edge.withAlpha(.16f));
    g.drawRoundedRectangle(r.expanded(1.2f),corner+1,3.f);
    g.setColour(fill);
    g.fillRoundedRectangle(r,corner);
    g.setColour(edge);
    g.drawRoundedRectangle(r.reduced(1),corner,2.3f);
}
const Colour flat(0xff07407f),lit(0xff139cd0),pale(0xffc3e9fa);
// A small padlock. Shown on locked settings, and faintly on everything else in lock mode.
inline void padlock(Graphics& g,juce::Point<float> c,float s,bool shut){
    const auto col=shut?gold:white.withAlpha(.55f);
    Path hoop;
    const float lean=shut?0.f:s*.20f;
    hoop.addCentredArc(c.x+lean,c.y-s*.10f,s*.24f,s*.30f,0,-MathConstants<float>::halfPi,MathConstants<float>::halfPi,true);
    g.setColour(deep.withAlpha(.85f)); g.fillEllipse(Rectangle<float>(s*1.35f,s*1.35f).withCentre(c));
    g.setColour(col);
    g.strokePath(hoop,PathStrokeType(s*.12f));
    g.fillRoundedRectangle(Rectangle<float>(s*.70f,s*.48f).withCentre({c.x,c.y+s*.16f}),s*.08f);
}
// Mixed into every control that can be locked.
struct Lockable {
    virtual ~Lockable()=default;
    ArpProcessor* host=nullptr;
    String lockId;
    void allowLock(ArpProcessor& p,const String& id){host=&p;lockId=id;}
    bool shut() const{return host!=nullptr&&host->isLocked(lockId);}
    bool showsLock() const{return host!=nullptr&&(host->lockMode||shut());}
    // True when the click was about the lock and the control should ignore it.
    bool lockClick(const MouseEvent& e){
        swallow=host!=nullptr&&(host->lockMode||e.mods.isPopupMenu());
        if(swallow) host->toggleLock(lockId);
        return swallow;
    }
    bool swallow=false;
};
struct Dial final : Slider, Lockable {
    bool bar=false,root=false,integer=false;
    double initial=0;
    float small=26;
    void mouseDown(const MouseEvent& e) override{if(lockClick(e)) repaint(); else Slider::mouseDown(e);}
    void mouseDrag(const MouseEvent& e) override{if(!swallow) Slider::mouseDrag(e);}
    void mouseUp(const MouseEvent& e) override{if(!swallow) Slider::mouseUp(e);swallow=false;}
    void mouseDoubleClick(const MouseEvent& e) override{if(host==nullptr||(!host->lockMode&&!e.mods.isPopupMenu())) Slider::mouseDoubleClick(e);}
    std::function<String(double)> kind;
    String label;
    std::function<String(double)> format;
    String shown(){
        const double v=getValue();
        return format?format(v):root?MidiMessage::getMidiNoteName(roundToInt(v),true,true,5):integer?String(roundToInt(v)):String(v,2);
    }
    void paint(Graphics& g) override{
        auto r=getLocalBounds().toFloat();
        const float p=(float)valueToProportionOfLength(getValue());
        const bool hot=isMouseOverOrDragging();
        if(bar){
            auto box=r.reduced(1);
            const float zero=getMinimum()<0?(float)valueToProportionOfLength(0):0.f;
            g.setColour(flat);
            g.fillRect(box);
            g.setColour(lit);
            g.fillRect(box.getX()+box.getWidth()*jmin(p,zero),box.getY(),box.getWidth()*std::abs(p-zero),box.getHeight());
            g.setColour(hot?cyan:pale);
            g.drawRect(box,2.f);
            text(g,shown(),getLocalBounds(),small);
            if(showsLock()) padlock(g,{r.getRight()-17,r.getCentreY()},18,shut());
            return;
        }
        const float top=label.isEmpty()?0.f:r.getHeight()*.155f,box=r.getHeight()*.19f;
        const float d=jmin(r.getWidth()-8,r.getHeight()-top-box-6);
        const juce::Point<float> c(r.getCentreX(),top+d*.5f+2);
        const float R=d*.5f-5,cap=R*.77f;
        if(label.isNotEmpty()) text(g,label,getLocalBounds().withHeight(roundToInt(top)),top*.80f,Justification::centred,hot?white:cyan);
        const float start=-2.45f,sweep=4.9f,angle=start+sweep*p;
        const float zero=getMinimum()<0?start+sweep*(float)valueToProportionOfLength(0):start;
        const float track=jmax(3.f,R*.12f);
        Path arc;
        arc.addCentredArc(c.x,c.y,R,R,0,start,start+sweep,true);
        g.setColour(Colour(0xff031634));
        g.strokePath(arc,PathStrokeType(track+3,PathStrokeType::curved,PathStrokeType::rounded));
        g.setColour(Colour(0xff0b4c88));
        g.strokePath(arc,PathStrokeType(track-1,PathStrokeType::curved,PathStrokeType::rounded));
        if(std::abs(angle-zero)>.02f){
            Path on;
            on.addCentredArc(c.x,c.y,R,R,0,jmin(zero,angle),jmax(zero,angle),true);
            g.setColour(Colour(0x3353baff));
            g.strokePath(on,PathStrokeType(track*2.6f,PathStrokeType::curved,PathStrokeType::rounded));
            g.setColour(Colour(0xff6fdcf2));
            g.strokePath(on,PathStrokeType(track,PathStrokeType::curved,PathStrokeType::rounded));
            g.setColour(Colour(0xffffffff));
            g.strokePath(on,PathStrokeType(track*.36f,PathStrokeType::curved,PathStrokeType::rounded));
        }
        // cap: shadow, knurled rim, domed face
        const float drop=cap*.20f;
        g.setGradientFill(ColourGradient(Colour(0xd0000208),c.x,c.y+drop,Colour(0x00000208),c.x+cap*1.28f,c.y+drop,true));
        g.fillEllipse(Rectangle<float>(cap*2.56f,cap*2.56f).withCentre({c.x,c.y+drop}));
        auto rim=Rectangle<float>(cap*2,cap*2).withCentre(c);
        g.setGradientFill(ColourGradient(Colour(0xffe6eef5),c.x,rim.getY(),Colour(0xff0a2a52),c.x,rim.getBottom(),false));
        g.fillEllipse(rim);
        g.setGradientFill(ColourGradient(Colour(0xff8fb4cf),c.x,rim.getY(),Colour(0xff0b3a69),c.x,rim.getBottom(),false));
        g.fillEllipse(rim.reduced(cap*.045f));
        for(int i=0;i<30;++i){
            const float a=angle+MathConstants<float>::twoPi*i/30.f;
            const float light=.5f+.5f*std::cos(a+.5f);
            g.setColour(Colour(0xffeaf6ff).withAlpha(.08f+.34f*light));
            g.drawLine(Line<float>(c.getPointOnCircumference(cap*.82f,a),c.getPointOnCircumference(cap*.95f,a)),jmax(1.f,cap*.045f));
        }
        auto face=Rectangle<float>(cap*1.56f,cap*1.56f).withCentre(c);
        g.setColour(Colour(0xff06254b));
        g.fillEllipse(face.expanded(cap*.035f));
        g.setGradientFill(ColourGradient(Colour(0xffc9dce9),face.getX()+face.getWidth()*.30f,face.getY(),Colour(0xff2a6f9f),face.getRight()-face.getWidth()*.22f,face.getBottom(),false));
        g.fillEllipse(face);
        g.setGradientFill(ColourGradient(white.withAlpha(.34f),c.x-cap*.22f,c.y-cap*.48f,white.withAlpha(0.f),c.x-cap*.22f,c.y+cap*.16f,true));
        g.fillEllipse(face.reduced(cap*.05f));
        g.setGradientFill(ColourGradient(white.withAlpha(.55f),0,face.getY(),white.withAlpha(0.f),0,c.y,false));
        g.drawEllipse(face.reduced(cap*.02f),jmax(1.f,cap*.035f));
        Line<float> pointer(c.getPointOnCircumference(cap*.30f,angle),c.getPointOnCircumference(cap*.72f,angle));
        g.setColour(Colours::white.withAlpha(.35f)); g.drawLine(pointer.withLengthenedEnd(1.f),cap*.20f);
        g.setColour(Colour(0xff052e67)); g.drawLine(pointer,jmax(2.4f,cap*.12f));
        if(hot||hasKeyboardFocus(false)){g.setColour(cyan.withAlpha(.55f));g.drawEllipse(rim.expanded(1.5f),1.6f);}
        auto value=r.withTrimmedTop(r.getHeight()-box).reduced(r.getWidth()*.05f,1);
        g.setColour(flat);
        g.fillRect(value);
        g.setColour(Colour(0xffb5def2));
        g.drawRect(value,2.f);
        text(g,shown(),value.toNearestInt(),box*.70f);
        if(showsLock()) padlock(g,{c.x+R*.98f,c.y-R*.80f},jmax(15.f,R*.42f),shut());
    }
};
struct Menu final : ComboBox, Lockable {
    int initial=1;
    void mouseDown(const MouseEvent& e) override{if(lockClick(e)) repaint(); else ComboBox::mouseDown(e);}
    void mouseUp(const MouseEvent& e) override{if(!swallow) ComboBox::mouseUp(e);swallow=false;}
    void mouseDrag(const MouseEvent& e) override{if(!swallow) ComboBox::mouseDrag(e);}
    void paint(Graphics& g) override{
        auto r=getLocalBounds();
        const bool hot=isMouseOverOrDragging()||hasKeyboardFocus(true);
        retro(g,r.toFloat().reduced(3),5,flat,hot?cyan:line);
        text(g,getText(),r.withTrimmedLeft(16).withTrimmedRight(46),28,Justification::centredLeft);
        const auto c=r.removeFromRight(48).toFloat().getCentre();
        Path p;
        p.startNewSubPath(c.x-11,c.y-5); p.quadraticTo(c.x-4,c.y+4,c.x,c.y+5); p.quadraticTo(c.x+4,c.y+4,c.x+11,c.y-5);
        g.setColour(white);
        g.strokePath(p,PathStrokeType(4.2f,PathStrokeType::curved,PathStrokeType::rounded));
        if(showsLock()) padlock(g,{(float)getWidth()-62,getHeight()*.5f},21,shut());
    }
    void resized() override{
        ComboBox::resized();
        for(int i=0;i<getNumChildComponents();++i)
            if(auto* label=dynamic_cast<Label*>(getChildComponent(i)))
                label->setAlpha(0.f);
    }
};
struct Key final : Button {
    explicit Key(const String& t={}):Button(t){setButtonText(t);setMouseCursor(MouseCursor::PointingHandCursor);}
    float size=22;
    bool arrow=false;
    Colour tint=line;
    std::function<void()> onRight;
    void mouseDown(const MouseEvent& e) override{if(e.mods.isPopupMenu()&&onRight){onRight();return;}Button::mouseDown(e);}
    void paintButton(Graphics& g,bool over,bool down) override{
        auto r=getLocalBounds().toFloat().reduced(2.5f);
        const bool on=getToggleState();
        const auto edge=over||hasKeyboardFocus(true)?cyan:tint;
        retro(g,r,5,on?lit:down?Colour(0xff0f69ad):flat,edge);
        auto area=getLocalBounds().translated(0,down?1:0);
        if(arrow){
            auto c=area.removeFromRight(34).toFloat().getCentre();
            Path p;
            p.startNewSubPath(c.x-9,c.y-4); p.lineTo(c.x-1,c.y+4); p.lineTo(c.x+7,c.y-4);
            g.setColour(white);
            g.strokePath(p,PathStrokeType(3.6f,PathStrokeType::curved,PathStrokeType::rounded));
            area.removeFromLeft(10);
        }
        panel::text(g,getButtonText(),area,size,Justification::centred,on?white:white.withAlpha(.95f));
    }
};
inline void ball(Graphics& g,Rectangle<float> d,Colour c,bool on){
    g.setColour(Colour(0x70000208)); g.fillEllipse(d.translated(0,2.5f).expanded(1));
    g.setGradientFill(ColourGradient(c.brighter(.5f),d.getX()+d.getWidth()*.35f,d.getY()+d.getHeight()*.25f,c.darker(.35f),d.getRight(),d.getBottom(),true));
    g.fillEllipse(d);
    g.setColour(white.withAlpha(.55f)); g.fillEllipse(d.reduced(d.getWidth()*.30f,d.getHeight()*.38f).translated(-d.getWidth()*.10f,-d.getHeight()*.22f));
    g.setColour(on?cyan:white.withAlpha(.4f)); g.drawEllipse(on?d.expanded(3):d,on?2.6f:1.2f);
}
// Theme list. Covers the screen while open so a click anywhere else closes it.
struct ThemeList final : Component {
    std::function<void(int)> pick;
    int current=0,over=-1;
    static Rectangle<int> box(){return {368,212,270,8*44+16};}
    static Rectangle<int> item(int i){return {376,220+i*44,254,44};}
    int at(juce::Point<int> p) const{for(int i=0;i<finishArt::count;++i) if(item(i).contains(p)) return i;return -1;}
    void paint(Graphics& g) override{
        plate(g,box().toFloat(),10,Colour(0xff0c64a8),Colour(0xff06376e),line,12);
        for(int i=0;i<finishArt::count;++i){
            auto r=item(i);
            if(i==over||i==current){
                g.setColour(Colour(i==over?0xff1793c8:0xff0f69ad));
                g.fillRoundedRectangle(r.toFloat().reduced(1),5);
            }
            auto dot=Rectangle<float>(26,26).withCentre({r.getX()+25.f,(float)r.getCentreY()});
            ball(g,dot,Colour(finishArt::finishes[i].body),i==current);
            text(g,finishArt::finishes[i].name,r.withTrimmedLeft(50),25,Justification::centredLeft);
        }
    }
    void mouseMove(const MouseEvent& e) override{int n=at(e.getPosition());if(n!=over){over=n;repaint();}}
    void mouseDown(const MouseEvent& e) override{
        int n=at(e.getPosition());
        if(n>=0){if(pick) pick(n);}
        if(n>=0||!box().contains(e.getPosition())) setVisible(false);
    }
};
}
// A random but usable value for a page knob.
inline float rollKnob(const KnobInfo& k,Random& r){
    const String id(k.id);
    NormalisableRange<float> range(k.lo,k.hi);
    if(k.centre>0) range.setSkewForCentre(k.centre);
    const float x=r.nextFloat();
    const bool rare=r.nextInt(3)==0;
    float p=rare?0.f:.6f*x;
    if(id=="fxcut") p=rare?1.f:.45f+.5f*x;
    else if(id=="camt") p=.15f+.6f*x;
    else if(id=="fxtype") p=r.nextInt(5)==0?.5f*(float)(1+r.nextInt(2)):0.f;
    else if(id=="fxwidth") p=.4f+.6f*x;
    else if(id=="dtime"||id=="vsize") p=x;
    else if(id=="fxcrush"||id=="fxdrive"||id=="vmix"||id=="dmix") p=rare?0.f:.45f*x;
    else if(id=="pan") p=.25f+.5f*x;
    else if(id=="fine") p=.44f+.12f*x;
    else if(id=="lowcut") p=r.nextInt(2)?0.f:.5f*x;
    else if(id=="highcut") p=rare?1.f:.45f+.55f*x;
    else if(id=="sdrive") p=r.nextInt(2)?0.f:.5f*x;
    else if(id=="splay") p=rare?.5f+.5f*x:1.f;
    else if(id=="late"||id=="spread") p=r.nextInt(2)?0.f:.25f*x;
    else if(id=="touch") p=.4f+.6f*x;
    else if(id=="satt") p=r.nextInt(3)?0.f:.3f*x;
    else if(id=="srel") p=.3f+.5f*x;
    else if(id=="walk") p=r.nextInt(2)?0.f:.5f*x;
    const float v=range.convertFrom0to1(jlimit(0.f,1.f,p));
    return k.hi-k.lo<12?std::round(v):v;
}
// Two rows of knobs, used by the FX, CHAOS and per-slot SOUND pages.
class KnobGrid final : public Component {
public:
    KnobGrid(ArpProcessor& p,const KnobInfo* info,int howMany=12):total((size_t)howMany),across(howMany/2),proc(p),infos(info){
        setInterceptsMouseClicks(false,true);
        for(int i=0;i<howMany;++i){
            auto& d=dials[(size_t)i];
            d.label=info[i].label;
            d.setName(info[i].label);
            d.setSliderStyle(Slider::RotaryHorizontalVerticalDrag);
            d.setTextBoxStyle(Slider::NoTextBox,false,0,0);
            d.setMouseCursor(MouseCursor::UpDownResizeCursor);
            d.initial=info[i].def;
            const String id(info[i].id),unit(info[i].unit);
            addAndMakeVisible(d);
            d.kind=[id,unit](double v){
                if(id=="fxtype") return String(v<.5?"LOW":v<1.5?"HIGH":"BAND");
                if(id=="dtime") return echoNames[roundToInt(v)];
                if(id=="insrc") return sourceNames[roundToInt(v)];
                if(id=="inchord") return chordNames[roundToInt(v)];
                if(id=="inlen"||id=="inhold") return v>=1000?String(v*.001,2)+" s":String(roundToInt(v))+" ms";
                if(unit==" Hz") return v>=19900?String("OPEN"):v>=1000?String(v*.001,1)+" kHz":v<=20.5?String("OFF"):String(roundToInt(v))+" Hz";
                if(id=="pan"){const int n=roundToInt(v);return n==0?String("CENTRE"):n<0?"L "+String(-n):"R "+String(n);}
                return String(roundToInt(v))+unit;
            };
        }
    }
    void bind(const String& tail){
        for(size_t i=0;i<total;++i){
            dials[i].format=nullptr;
            dials[i].allowLock(proc,infos[i].id+tail);
            links[i].reset();
            links[i]=std::make_unique<APVTS::SliderAttachment>(proc.params,infos[i].id+tail,dials[i]);
            dials[i].format=dials[i].kind;
            dials[i].setDoubleClickReturnValue(true,dials[i].initial);
        }
        at=-1; adjusting=false; repaint();
    }
    void set(const float* values){for(size_t i=0;i<total;++i) if(!dials[i].shut()) dials[i].setValue(values[i],sendNotificationSync);}
    void resized() override{
        const int w=getWidth()/across,h=getHeight()/2;
        for(int i=0;i<(int)total;++i) dials[(size_t)i].setBounds(i%across*w+4,i/across*h+2,w-8,h-5);
    }
    void paintOverChildren(Graphics& g) override{
        if(at<0) return;
        g.setColour(adjusting?panel::gold:panel::cyan);
        g.drawRoundedRectangle(dials[(size_t)at].getBounds().toFloat().expanded(1),9,3);
    }
    void move(int dx,int dy){
        if(at<0) at=0;
        else if(adjusting){turn((dx?dx:-dy)*2.);return;}
        else at=((at%across+dx+across)%across)+((at/across+dy+2)%2)*across;
        repaint();
    }
    void turn(double amount){
        if(at<0) at=0;
        auto& d=dials[(size_t)at];
        const double before=d.getValue();
        const bool list=d.getMaximum()-d.getMinimum()<12;
        if(list){if((tick=tick+std::abs(amount))>=(std::abs(amount)>1?1:4)){tick=0;d.setValue(before+(amount>0?1:-1),sendNotificationSync);}}
        else d.setValue(d.proportionOfLengthToValue(jlimit(0.,1.,d.valueToProportionOfLength(before)+amount*.012)),sendNotificationSync);
    }
    void confirm(){if(at>=0&&proc.lockMode){proc.toggleLock(dials[(size_t)at].lockId);repaint();return;}if(at<0) at=0; else adjusting=!adjusting; repaint();}
    void restore(){if(at>=0) dials[(size_t)at].setValue(dials[(size_t)at].initial,sendNotificationSync);}
    bool back(){if(!adjusting) return false; adjusting=false; repaint(); return true;}
private:
    size_t total;
    int across;
    ArpProcessor& proc;
    const KnobInfo* infos;
    std::array<panel::Dial,12> dials;
    std::array<std::unique_ptr<APVTS::SliderAttachment>,12> links;
    int at=-1;
    bool adjusting=false;
    double tick=0;
};
struct KnobPreset{const char* name;float values[12];};
class KnobPage final : public Component {
public:
    KnobPage(ArpProcessor& p,String heading,const KnobInfo* info,std::vector<KnobPreset> list,int howMany=12):grid(p,info,howMany),title(heading),presets(list),infos(info){
        addAndMakeVisible(grid);
        int x=736;
        auto place=[&](panel::Key& k,int w){x-=w;k.size=20;k.setBounds(x,9,w,36);x-=4;addAndMakeVisible(k);};
        place(close,82);
        if(howMany==12) place(dice,82);
        for(int i=(int)presets.size();--i>=0;){
            auto k=std::make_unique<panel::Key>(presets[(size_t)i].name);
            place(*k,28+(int)String(presets[(size_t)i].name).length()*11);
            k->onClick=[this,i]{grid.set(presets[(size_t)i].values);};
            keys.push_back(std::move(k));
        }
        dice.setTooltip("Random settings");
        dice.onClick=[this]{
            auto& r=Random::getSystemRandom();
            float v[12];
            for(int i=0;i<12;++i) v[i]=rollKnob(infos[i],r);
            grid.set(v);
        };
        close.onClick=[this]{setVisible(false);};
        grid.bind({});
    }
    KnobGrid grid;
    void open(){setVisible(true);toFront(false);}
    void resized() override{grid.setBounds(14,50,getWidth()-28,getHeight()-60);}
    String note;
    void paint(Graphics& g) override{
        panel::page(g,getLocalBounds(),title);
        if(note.isNotEmpty()) panel::text(g,note,{110,9,440,36},16,Justification::centredLeft,panel::white.withAlpha(.75f));
    }
private:
    String title;
    std::vector<KnobPreset> presets;
    const KnobInfo* infos;
    std::vector<std::unique_ptr<panel::Key>> keys;
    panel::Key dice{"DICE"},close{"DONE"};
};
// Drag anywhere: left to right is the filter, bottom to top is the chaos amount.
class ChaosPad final : public Component, public SettableTooltipClient {
public:
    explicit ChaosPad(ArpProcessor& p):proc(p){setMouseCursor(MouseCursor::CrosshairCursor);setTooltip("Left to right: filter. Up: chaos. Double-click resets.");}
    void tick(){
        const auto now=spot();
        if(now!=seen){seen=now;repaint();}
        if(trail.size()>0){trail.pop_front();repaint();}
    }
    void paint(Graphics& g) override{
        using namespace panel;
        auto r=getLocalBounds().toFloat().reduced(2);
        well(g,r,9);
        auto in=r.reduced(6);
        const float amount=1.f-(spot().y-in.getY())/in.getHeight();
        g.setGradientFill(ColourGradient(Colour(0xffff4fa3).withAlpha(.10f+.55f*amount),in.getX(),in.getY(),Colour(0xff139cd0).withAlpha(.35f),in.getX(),in.getBottom(),false));
        g.fillRoundedRectangle(in,5);
        g.setColour(white.withAlpha(.10f));
        for(int i=1;i<4;++i){g.fillRect(in.getX()+in.getWidth()*i/4,in.getY(),1.2f,in.getHeight());g.fillRect(in.getX(),in.getY()+in.getHeight()*i/4,in.getWidth(),1.2f);}
        int n=0;
        for(auto& t:trail){g.setColour(cyan.withAlpha(.05f+.03f*n++));g.fillEllipse(Rectangle<float>(16,16).withCentre(t));}
        const auto c=spot();
        g.setColour(cyan.withAlpha(.25f));g.fillEllipse(Rectangle<float>(38,38).withCentre(c));
        ball(g,Rectangle<float>(20,20).withCentre(c),Colour(0xffdff8ff),false);
        text(g,"CHAOS",getLocalBounds().removeFromTop(34),18,Justification::centred,white.withAlpha(.75f));
        text(g,"FILTER",getLocalBounds().removeFromBottom(32),18,Justification::centred,white.withAlpha(.75f));
    }
    void mouseDown(const MouseEvent& e) override{for(auto* id:{"fxcut","camt"}) proc.params.getParameter(id)->beginChangeGesture();mouseDrag(e);}
    void mouseDrag(const MouseEvent& e) override{
        auto in=getLocalBounds().toFloat().reduced(16,18);
        proc.params.getParameter("fxcut")->setValueNotifyingHost(jlimit(0.f,1.f,(e.position.x-in.getX())/in.getWidth()));
        proc.params.getParameter("camt")->setValueNotifyingHost(jlimit(0.f,1.f,(in.getBottom()-e.position.y)/in.getHeight()));
        trail.push_back(spot());
        while(trail.size()>18) trail.pop_front();
        repaint();
    }
    void mouseUp(const MouseEvent&) override{for(auto* id:{"fxcut","camt"}) proc.params.getParameter(id)->endChangeGesture();}
    void mouseDoubleClick(const MouseEvent&) override{proc.restore("fxcut");proc.restore("camt");}
private:
    juce::Point<float> spot() const{
        auto in=getLocalBounds().toFloat().reduced(16,18);
        return {in.getX()+in.getWidth()*proc.params.getParameter("fxcut")->getValue(),in.getBottom()-in.getHeight()*proc.params.getParameter("camt")->getValue()};
    }
    ArpProcessor& proc;
    juce::Point<float> seen;
    std::deque<juce::Point<float>> trail;
};
struct Meter final : Component {
    float level[2]{},peak[2]{};
    Meter(){setInterceptsMouseClicks(false,false);}
    void tick(ArpProcessor& p){
        bool moved=false;
        for(int c=0;c<2;++c){
            const float in=jlimit(0.f,1.f,(Decibels::gainToDecibels(p.meter[c].exchange(0.f),-60.f)+48.f)/51.f);
            const float next=jmax(in,level[c]-.035f),top=jmax(next,peak[c]-.008f);
            moved=moved||std::abs(next-level[c])>.002f||std::abs(top-peak[c])>.002f;
            level[c]=next; peak[c]=top;
        }
        if(moved) repaint();
    }
    void paint(Graphics& g) override{
        panel::well(g,getLocalBounds().toFloat().reduced(2),9);
        const int n=17;
        const float h=(getHeight()-20)/(float)n,w=(getWidth()-34)*.5f;
        for(int c=0;c<2;++c) for(int i=0;i<n;++i){
            const float at=i/(float)n;
            const bool on=at<level[c],top=peak[c]>.02f&&i==jmin(n-1,(int)(peak[c]*n));
            Rectangle<float> r(12+c*(w+10),getHeight()-10-(i+1)*h,w,h-3);
            const auto col=at>.93f?Colour(0xffff5470):at>.80f?panel::gold:Colour(0xff7fe3f3);
            g.setColour(on||top?col:Colour(0xff0a3b70));
            g.fillRoundedRectangle(r,2);
            if(on){g.setColour(panel::white.withAlpha(.35f));g.fillRect(r.withHeight(1.4f).reduced(2,0));}
        }
    }
};
// Trims one slot: drag the edges on the waveform, or the bars underneath it.
class SampleEdit final : public Component {
    ArpProcessor& proc;
public:
    explicit SampleEdit(ArpProcessor& p):proc(p){
        const char* titles[]={"START","END","FADE IN","FADE OUT"};
        for(int i=0;i<4;++i){
            auto& b=bars[i];
            b.bar=true;
            b.setName(titles[i]);
            b.setSliderStyle(Slider::LinearHorizontal);
            b.setTextBoxStyle(Slider::NoTextBox,false,0,0);
            b.setMouseCursor(MouseCursor::LeftRightResizeCursor);
            addAndMakeVisible(b);
            b.setBounds(18+i*181,296,171,36);
            b.onValueChange=[this,i]{keepOrder(i);repaint();};
        }
        Component* keys[]={&tone,&play,&reverse,&reset,&close};
        const int w[]={92,78,106,82,82};
        int x=736;
        for(int i=4;i>=0;--i){x-=w[i];keys[i]->setBounds(x,9,w[i],36);x-=4;addAndMakeVisible(keys[i]);}
        for(auto* k:{&tone,&play,&reverse,&reset,&close}) k->size=20;
        addChildComponent(sound);
        sound.setBounds(14,50,722,286);
        tone.setTooltip("Switch between trimming the sample and shaping its sound");
        tone.onClick=[this]{showSound(!sound.isVisible());};
        reverse.setClickingTogglesState(true);
        play.onClick=[this]{proc.previewRequest=proc.previewPos.load()>=0?-2:slot;};
        reset.onClick=[this]{if(sound.isVisible()) proc.resetSound(slot); else{proc.resetEdit(slot);viewA=0;viewB=1;refresh();}};
        close.onClick=[this]{shut();};
    }
    int slot=-1;
    bool onSound() const{return sound.isVisible();}
    void showSound(bool on){
        sound.setVisible(on);
        for(auto& b:bars) b.setVisible(!on);
        reverse.setVisible(!on||ArpProcessor::liveSlot(slot));
        tone.setButtonText(on?"TRIM":"SOUND");
        repaint();
    }
    void open(int i){
        const bool keep=slot>=0&&sound.isVisible();
        shut();
        slot=i;
        sound.bind(String(i+1));
        const bool live=ArpProcessor::liveSlot(i);
        showSound(keep||live);
        tone.setVisible(!live);
        play.setVisible(!live);
        const char* ids[]={"start","end","fadein","fadeout"};
        for(int k=0;k<4;++k){
            bars[k].format=nullptr;
            auto id=ids[k]+String(i+1);
            bars[k].allowLock(proc,id);
            links[k]=std::make_unique<APVTS::SliderAttachment>(proc.params,id,bars[k]);
            auto* param=proc.params.getParameter(id);
            bars[k].initial=param->convertFrom0to1(param->getDefaultValue());
            bars[k].setDoubleClickReturnValue(true,bars[k].initial);
            if(k<2) bars[k].format=[this](double v){return String(v*length,3)+" s";};
            else bars[k].format=[](double v){return String(roundToInt(v))+" ms";};
        }
        link=std::make_unique<APVTS::ButtonAttachment>(proc.params,"reverse"+String(i+1),reverse);
        viewA=0;viewB=1;
        refresh();
        setVisible(true);
    }
    void shut(){
        if(slot>=0) proc.previewRequest=-2;
        for(auto& l:links) l.reset();
        link.reset();
        slot=chosen=-1;
        setVisible(false);
    }
    void refresh(){
        if(slot<0) return;
        std::vector<float> p;
        proc.getDisplay(slot,p,name);
        length=proc.seconds(slot);
        if(length<=0){shut();return;}
        columns.resize((size_t)wave().getWidth());
        proc.getColumns(slot,viewA,viewB,columns);
        repaint();
    }
    // Console control: pick a bar, then nudge it.
    int chosen=-1;
    void choose(int d){chosen=chosen<0?0:(chosen+d+4)%4;repaint();}
    void nudge(int d){
        if(chosen<0) chosen=0;
        auto& b=bars[chosen];
        b.setValue(b.getValue()+d*(chosen<2?(viewB-viewA)*.005:5.),sendNotificationSync);
        const double gap=jmin(.5,.003/jmax(.003,length));
        if(chosen==0&&b.getValue()>bars[1].getValue()-gap) b.setValue(bars[1].getValue()-gap);
        if(chosen==1&&b.getValue()<bars[0].getValue()+gap) b.setValue(bars[0].getValue()+gap);
        repaint();
    }
    KnobGrid sound{proc,soundKnobs};
    void togglePlay(){play.triggerClick();}
    void toggleReverse(){reverse.triggerClick();}
    void tick(){
        if(slot<0) return;
        float now=proc.previewPos.load();
        play.setButtonText(now>=0?"STOP":"PLAY");
        if(now!=head){head=now;repaint(wave().expanded(2));}
    }
    void paint(Graphics& g) override{
        using namespace panel;
        page(g,getLocalBounds(),{});
        text(g,String(slot+1)+"  "+name,{22,9,260,36},22,Justification::centredLeft);
        if(sound.isVisible()) return;
        auto w=wave();
        well(g,w.toFloat().expanded(3),7);
        const float mid=(float)w.getCentreY(),half=w.getHeight()*.5f-4;
        const double a=lo(),b=hi();
        const double fi=length>0?bars[2].getValue()*.001/length:0,fo=length>0?bars[3].getValue()*.001/length:0;
        // Fades follow playback, so they swap sides when the sample is reversed.
        const bool rev=reverse.getToggleState();
        const double left=jmin(b-a,rev?fo:fi),right=jmin(b-a,rev?fi:fo);
        for(size_t i=0;i<columns.size();++i){
            const double at=viewA+(viewB-viewA)*(double)i/(double)columns.size();
            const bool in=at>=a&&at<=b;
            float k=1;
            if(in&&left>0) k*=(float)jmin(1.,(at-a)/left);
            if(in&&right>0) k*=(float)jmin(1.,(b-at)/right);
            const float h=jmin(1.f,columns[i])*half*k+.6f;
            const float x=(float)w.getX()+(float)i;
            if(in) g.setGradientFill(ColourGradient(Colour(0xffffffff),x,mid-half*.9f,Colour(0xff7fdcf0),x,mid+half*.9f,false));
            else g.setColour(Colour(0xff1f6ca6));
            g.fillRect(x,mid-h,1.05f,h*2);
        }
        Graphics::ScopedSaveState save(g);
        g.reduceClipRegion(w);
        const float xa=toX(a),xb=toX(b);
        g.setColour(Colour(0x66101a33));
        g.fillRect((float)w.getX(),(float)w.getY(),jmax(0.f,xa-(float)w.getX()),(float)w.getHeight());
        g.fillRect(xb,(float)w.getY(),jmax(0.f,(float)w.getRight()-xb),(float)w.getHeight());
        g.setColour(white.withAlpha(.75f));
        if(left>0) g.drawLine(xa,(float)w.getBottom(),toX(a+left),(float)w.getY(),2);
        if(right>0) g.drawLine(toX(b-right),(float)w.getY(),xb,(float)w.getBottom(),2);
        for(int k=0;k<2;++k){
            const float x=k?xb:xa;
            g.setColour(white);
            g.fillRect(x-1.5f,(float)w.getY(),3.f,(float)w.getHeight());
            g.setColour(Colour(0xff139cd0));
            Rectangle<float> flag(k?x-22:x,(float)w.getY(),22,28);
            g.fillRect(flag);
            text(g,k?"E":"S",flag.toNearestInt(),20);
        }
        if(head>=0){
            g.setColour(Colour(0xffffd25a));
            g.fillRect(toX(head)-1.f,(float)w.getY(),2.5f,(float)w.getHeight());
        }
    }
    void paintOverChildren(Graphics& g) override{
        if(sound.isVisible()) return;
        for(auto& b:bars) panel::text(g,b.getName(),{b.getX(),268,b.getWidth(),26},18,Justification::centred,panel::cyan);
        if(chosen>=0){g.setColour(Colour(0xffffd25a));g.drawRect(bars[chosen].getBounds().expanded(3),3);}
    }
    void mouseMove(const MouseEvent& e) override{
        setMouseCursor(!sound.isVisible()&&wave().contains(e.getPosition())?MouseCursor::LeftRightResizeCursor:MouseCursor::NormalCursor);
    }
    void mouseDown(const MouseEvent& e) override{
        grab=-1;
        if(sound.isVisible()||!wave().contains(e.getPosition())) return;
        const float xa=toX(lo()),xb=toX(hi()),x=(float)e.x;
        grab=std::abs(x-xa)<std::abs(x-xb)||(xa==xb&&x<xa)?0:1;
        if(auto* p=param()) p->beginChangeGesture();
        mouseDrag(e);
    }
    void mouseDrag(const MouseEvent& e) override{
        if(grab<0) return;
        auto w=wave();
        const double at=jlimit(0.,1.,viewA+(viewB-viewA)*(e.x-w.getX())/(double)w.getWidth());
        bars[grab].setValue(at,sendNotificationSync);
    }
    void mouseUp(const MouseEvent&) override{
        if(grab>=0) if(auto* p=param()) p->endChangeGesture();
        grab=-1;
    }
    void mouseWheelMove(const MouseEvent& e,const MouseWheelDetails& d) override{
        auto w=wave();
        if(sound.isVisible()||!w.contains(e.getPosition())) return;
        double span=viewB-viewA;
        if(std::abs(d.deltaX)>std::abs(d.deltaY)||e.mods.isShiftDown())
            viewA-=(d.deltaX+d.deltaY)*span*.5;
        else{
            const double f=(e.x-w.getX())/(double)w.getWidth(),at=viewA+span*f;
            span=jlimit(jmin(1.,.002/jmax(.002,length)),1.,span*std::pow(2.,-d.deltaY*2.));
            viewA=at-span*f;
        }
        viewA=jlimit(0.,1.-span,viewA);
        viewB=viewA+span;
        refresh();
    }
private:
    static Rectangle<int> wave(){return {18,58,714,204};}
    double lo() const{return jmin(bars[0].getValue(),bars[1].getValue());}
    double hi() const{return jmax(bars[0].getValue(),bars[1].getValue());}
    float toX(double at) const{return (float)(wave().getX()+(at-viewA)/(viewB-viewA)*wave().getWidth());}
    RangedAudioParameter* param(){return proc.params.getParameter((grab?"end":"start")+String(slot+1));}
    void keepOrder(int i){
        if(i>1||length<=0||!(bars[i].isMouseButtonDown()||grab==i)) return;
        const double gap=jmin(.5,.003/length);
        if(i==0&&bars[0].getValue()>bars[1].getValue()-gap) bars[0].setValue(bars[1].getValue()-gap);
        if(i==1&&bars[1].getValue()<bars[0].getValue()+gap) bars[1].setValue(bars[0].getValue()+gap);
    }
    std::array<panel::Dial,4> bars;
    std::array<std::unique_ptr<APVTS::SliderAttachment>,4> links;
    std::unique_ptr<APVTS::ButtonAttachment> link;
    panel::Key tone{"SOUND"},play{"PLAY"},reverse{"REVERSE"},reset{"RESET"},close{"DONE"};
    std::vector<float> columns;
    String name;
    double length=0,viewA=0,viewB=1;
    float head=-1;
    int grab=-1;
};
class SettingsPage final : public Component {
public:
    explicit SettingsPage(ArpProcessor& p):proc(p){
        addAndMakeVisible(close); close.setBounds(640,10,96,38);
        addAndMakeVisible(reset); reset.setBounds(400,208,230,34);
        addAndMakeVisible(limit); limit.setBounds(250,208,144,34);
        limit.setClickingTogglesState(true);
        limitLink=std::make_unique<APVTS::ButtonAttachment>(proc.params,"limit",limit);
        limit.setTooltip("Stops the output from clipping");
        limit.size=reset.size=20;
        addAndMakeVisible(light); light.setBounds(250,133,230,32);
        light.bar=true;
        light.setSliderStyle(Slider::LinearHorizontal);
        light.setTextBoxStyle(Slider::NoTextBox,false,0,0);
        light.setRange(40,100,1);
        light.setDoubleClickReturnValue(true,100);
        light.format=[](double v){return String(roundToInt(v))+"%";};
        light.onValueChange=[this]{proc.brightness=(float)light.getValue()*.01f;if(changed) changed();};
        const char* names[]={"SMALL","MEDIUM","LARGE"};
        for(int i=0;i<3;++i){
            auto& k=sizes[i];
            k.setButtonText(names[i]); k.size=21;
            addAndMakeVisible(k); k.setBounds(250+i*122,170,116,34);
            k.onClick=[this,i]{if(resize) resize(i);};
        }
        addAndMakeVisible(less); less.setBounds(250,94,46,34);
        addAndMakeVisible(more); more.setBounds(434,94,46,34);
        addAndMakeVisible(amount); amount.setBounds(302,95,126,32);
        less.size=more.size=30;
        amount.bar=true;
        amount.setSliderStyle(Slider::LinearHorizontal);
        amount.setTextBoxStyle(Slider::NoTextBox,false,0,0);
        amount.format=[](double v){return String(roundToInt(v));};
        amountLink=std::make_unique<APVTS::SliderAttachment>(proc.params,"slots",amount);
        amount.setDoubleClickReturnValue(true,3);
        less.onClick=[this]{amount.setValue(amount.getValue()-1,sendNotificationSync);};
        more.onClick=[this]{amount.setValue(amount.getValue()+1,sendNotificationSync);};
        close.onClick=[this]{setVisible(false);};
        reset.onClick=[this]{if(resetKnobs) resetKnobs();};
    }
    std::function<void()> changed,resetKnobs;
    std::function<void(int)> pick,resize;
    int row=-1;
    void open(){row=-1;sync();setVisible(true);toFront(false);}
    void sync(){light.setValue(proc.brightness.load()*100,dontSendNotification);repaint();}
    void move(int d){row=row<0?0:(row+d+5)%5;repaint();}
    void adjust(int d){
        if(row<0) row=0;
        if(row==0&&pick) pick((proc.finish.load()+d+finishArt::count)%finishArt::count);
        if(row==1) amount.setValue(amount.getValue()+d,sendNotificationSync);
        if(row==2) light.setValue(light.getValue()+d*5,sendNotificationSync);
        if(row==3&&resize){int w=proc.editorWidth.load();resize(jlimit(0,2,(w<1100?0:w<1500?1:2)+d));}
        repaint();
    }
    void confirm(){if(row==4) limit.triggerClick();}
    void paint(Graphics& g) override{
        using namespace panel;
        page(g,getLocalBounds(),"SETTINGS");
        const char* labels[]={"THEME","ONESHOTS","BRIGHTNESS","WINDOW SIZE","OUTPUT"};
        for(int i=0;i<5;++i){
            if(i==row){g.setColour(Colour(0xffffd25a));g.drawRoundedRectangle(12.f,53.f+(float)i*38,726,38,6,2.5f);}
            text(g,labels[i],{26,54+i*38,210,36},23,Justification::centredLeft);
        }
        for(int i=0;i<finishArt::count;++i){
            auto d=dot(i);
            ball(g,d,Colour(finishArt::finishes[i].body),i==proc.finish.load());
        }
        text(g,finishArt::finishes[proc.finish.load()].name,{580,54,156,36},21,Justification::centredLeft);
        text(g,"1 to "+String(maxSlots)+", hidden ones keep their sample",{492,94,250,34},16,Justification::centredLeft);
        well(g,{14,250,722,88},8);
        const char* help[]={"D-PAD  move     X  adjust / load / edit     O  back     TRIANGLE  reset     SQUARE  edit",
            "STICK  change selected value     VOL  gain     NOTE  hear sample     SCREEN  brightness",
            "START  play a test chord     SELECT  next pattern     HOME  settings, or close a page"};
        for(int i=0;i<3;++i) text(g,help[i],{20,252+i*28,710,28},17,Justification::centred,white.withAlpha(.85f));
    }
    void mouseDown(const MouseEvent& e) override{
        for(int i=0;i<finishArt::count;++i) if(dot(i).expanded(5).contains(e.position)){if(pick) pick(i);repaint();}
    }
private:
    static Rectangle<float> dot(int i){return {254.f+(float)i*40,58,28,28};}
    ArpProcessor& proc;
    panel::Key close{"DONE"},reset{"RESET MAIN KNOBS"},limit{"LIMITER"};
    std::unique_ptr<APVTS::ButtonAttachment> limitLink;
    panel::Dial light,amount;
    panel::Key less{"-"},more{"+"};
    std::unique_ptr<APVTS::SliderAttachment> amountLink;
    std::array<panel::Key,3> sizes;
};
// The arp's step row and its extra controls. The RATE, PATTERN and MODE menus stay visible below.
class ArpPage final : public Component {
public:
    explicit ArpPage(ArpProcessor& p):proc(p){
        panel::Key* keys[]={&sync,&latch,&shuffle,&reset,&close};
        const int w[]={150,96,110,90,90};
        int x=736;
        for(int i=4;i>=0;--i){x-=w[i];keys[i]->setBounds(x,8,w[i],34);keys[i]->size=21;x-=6;addAndMakeVisible(keys[i]);}
        const char* ids[]={"steps","chance","human","key","scale","transpose"};
        const char* names[]={"STEPS ","CHANCE ","HUMANIZE ","KEY ","SCALE ","TRANSPOSE "};
        for(int i=0;i<6;++i){
            auto& d=bars[i];
            d.bar=true;
            d.setSliderStyle(Slider::LinearHorizontal);
            d.setTextBoxStyle(Slider::NoTextBox,false,0,0);
            d.setMouseCursor(MouseCursor::LeftRightResizeCursor);
            d.small=19;
            addAndMakeVisible(d);
            d.setBounds(62+i%3*225,218+i/3*34,216,31);
            links[i]=std::make_unique<APVTS::SliderAttachment>(proc.params,ids[i],d);
            d.allowLock(proc,ids[i]);
            auto* param=proc.params.getParameter(ids[i]);
            d.setDoubleClickReturnValue(true,param->convertFrom0to1(param->getDefaultValue()));
            d.format=[n=String(names[i]),i](double v){
                const int k=roundToInt(v);
                return n+(i==3?keyNames[k]:i==4?scaleNames[k].toUpperCase():(i==5&&k>0?"+":"")+String(k)+(i==1||i==2?"%":""));
            };
        }
        latch.setClickingTogglesState(true);
        latchLink=std::make_unique<APVTS::ButtonAttachment>(proc.params,"latch",latch);
        sync.setTooltip("Song: steps follow the DAW's timeline. Key: steps restart when you play.");
        latch.setTooltip("Keep playing after you let go");
        sync.onClick=[this]{put("sync",raw("sync")>.5f?0.f:1.f);};
        shuffle.onClick=[this]{
            Random r;
            const int notes[]={0,0,0,0,0,12,12,-12,7,5};
            for(int i=0;i<maxSteps;++i){
                if(!rowShut(0)) put(0,i,r.nextFloat()<.82f?1.f:0.f);
                if(!rowShut(1)) put(1,i,(float)(55+r.nextInt(46)));
                if(!rowShut(2)) put(2,i,(float)notes[r.nextInt(10)]);
                if(!rowShut(3)) put(3,i,r.nextFloat()<.14f?(float)(2+r.nextInt(2)):1.f);
            }
        };
        reset.onClick=[this]{for(int i=0;i<maxSteps;++i) for(int k=0;k<4;++k) if(!rowShut(k)) restore(k,i);};
        close.onClick=[this]{setVisible(false);};
    }
    void open(){col=-1;tick();setVisible(true);toFront(false);}
    void tick(){
        double sum=raw("sync")*7+raw("steps")*11+proc.uiStep.load()*1000;
        for(int i=0;i<maxSteps;++i) for(int k=0;k<4;++k) sum+=value(k,i)*(k*17+i+1.37);
        if(sum!=seen){
            seen=sum;
            sync.setButtonText(raw("sync")>.5f?"SYNC: KEY":"SYNC: SONG");
            repaint();
        }
    }
    // Console control.
    void move(int dx,int dy){
        if(col<0){col=0;line_=0;}
        else{col=(col+dx+maxSteps)%maxSteps;line_=(line_+dy+4)%4;}
        repaint();
    }
    void toggle(){if(col<0) move(0,0);put(0,col,value(0,col)>.5f?0.f:1.f);}
    void nudge(int d){
        if(col<0) move(0,0);
        const float lo[]={0,0,-24,1},hi[]={1,100,24,4};
        put(line_,col,jlimit(lo[line_],hi[line_],value(line_,col)+(float)(d*(line_==1?5:1))));
    }
    void restoreChosen(){if(col>=0) for(int k=0;k<4;++k) restore(k,col);}
    void paint(Graphics& g) override{
        using namespace panel;
        page(g,getLocalBounds(),"ARP");
        const char* names[]={"STEP","VEL","NOTE","HITS"};
        const int count=(int)raw("steps"),now=proc.uiStep.load();
        for(int k=0;k<4;++k){
            const bool shut=rowShut(k),shows=shut||proc.lockMode;
            auto name=Rectangle<int>(10,cell(k,0).getY(),50,cell(k,0).getHeight());
            if(shows) name=k==1?name.withTrimmedBottom(24):name.withTrimmedRight(16);
            text(g,names[k],name,shows&&k!=1?13.f:16.f,Justification::centred,shut?gold:cyan);
            if(shows) padlock(g,k==1?juce::Point<float>(35.f,(float)cell(1,0).getCentreY()+14):juce::Point<float>(52.f,(float)cell(k,0).getCentreY()),14,shut);
        }
        for(int i=0;i<maxSteps;++i){
            const bool on=value(0,i)>.5f;
            const float fade=i>=count?.25f:on?1.f:.5f;
            if(i==now){g.setColour(Colour(0x5553baff));g.fillRoundedRectangle((float)cell(0,i).getX()-1,44,42,173,5);}
            auto box=cell(0,i).reduced(2);
            {
                Graphics::ScopedSaveState keep(g);
                g.setOpacity(1);
                g.setColour(on&&i<count?lit:deep);
                g.fillRect(box);
                g.setColour(pale.withAlpha(fade));
                g.drawRect(box,2);
            }
            label(g,String(i+1),box,18,i>=count?.3f:1.f);
            auto v=cell(1,i).reduced(2);
            well(g,v.toFloat(),4);
            const int h=roundToInt((float)v.getHeight()*value(1,i)*.01f);
            auto bar=v.withTop(v.getBottom()-h).toFloat().reduced(4,1.5f);
            g.setGradientFill(ColourGradient(Colour(0xffffffff).withAlpha(fade),bar.getX(),0,Colour(0xff5fd0ea).withAlpha(fade),bar.getRight(),0,false));
            g.fillRoundedRectangle(bar,2.5f);
            const int note=roundToInt(value(2,i));
            for(int k=2;k<4;++k){
                auto c=cell(k,i).reduced(2);
                const bool changed=k==2?note!=0:value(3,i)>1.5f;
                well(g,c.toFloat(),4);
                if(changed&&i<count){g.setColour(Colour(0xff139cd0).withAlpha(.75f));g.fillRoundedRectangle(c.toFloat().reduced(2),3);}
                label(g,k==2?(note>0?"+":"")+String(note):String(roundToInt(value(3,i))),c,18,fade);
            }
        }
        if(col>=0){g.setColour(gold);g.drawRoundedRectangle(cell(line_,col).toFloat(),5,3);}
    }
    void mouseMove(const MouseEvent& e) override{
        int k,i;
        setMouseCursor(!find(e.getPosition(),k,i)?MouseCursor::NormalCursor:k==1||k==2?MouseCursor::UpDownResizeCursor:MouseCursor::PointingHandCursor);
    }
    void mouseDown(const MouseEvent& e) override{
        held=-1;
        int i;
        // The row names lock and unlock their whole row.
        for(int k=0;k<4;++k) if(e.x<left&&e.y>=cell(k,0).getY()&&e.y<cell(k,0).getBottom()){proc.toggleLock(id(k,0));repaint();return;}
        if(!find(e.getPosition(),held,i)){held=-1;return;}
        column=i;
        from=value(held,i);
        if(e.mods.isPopupMenu()){restore(held,i);held=-1;return;}
        if(held==0){brush=from>.5f?0.f:1.f;put(0,i,brush);}
        if(held==1) mouseDrag(e);
        if(held==3) put(3,i,from>3.5f?1.f:from+1);
    }
    void mouseDrag(const MouseEvent& e) override{
        if(held<0||held==3) return;
        const int i=jlimit(0,maxSteps-1,(e.x-left)/pitch);
        if(held==0) put(0,i,brush);
        if(held==1){auto v=cell(1,i).reduced(2);put(1,i,jlimit(0.f,100.f,std::round((float)(v.getBottom()-e.y)*100.f/(float)v.getHeight())));}
        if(held==2) put(2,column,jlimit(-24.f,24.f,from+std::round((float)-e.getDistanceFromDragStartY()/7.f)));
    }
    void mouseDoubleClick(const MouseEvent& e) override{int k,i;if(find(e.getPosition(),k,i)&&k==2) restore(2,i);}
    void mouseWheelMove(const MouseEvent& e,const MouseWheelDetails& d) override{
        int k,i;
        if(!find(e.getPosition(),k,i)||d.deltaY==0) return;
        const float lo[]={0,0,-24,1},hi[]={1,100,24,4};
        put(k,i,jlimit(lo[k],hi[k],value(k,i)+(d.deltaY>0?1.f:-1.f)*(k==1?5.f:1.f)));
    }
private:
    static constexpr int left=62,pitch=42;
    static Rectangle<int> cell(int k,int i){
        const int y[]={46,78,152,184},h[]={31,73,31,31};
        return {left+i*pitch,y[k],pitch-2,h[k]};
    }
    static bool find(juce::Point<int> p,int& k,int& i){
        for(k=0;k<4;++k) for(i=0;i<maxSteps;++i) if(cell(k,i).contains(p)) return true;
        return false;
    }
    static void label(Graphics& g,const String& s,Rectangle<int> r,float size,float alpha){
        g.setFont(panel::font(size*1.1f));
        g.setColour(panel::white.withAlpha(alpha));
        g.drawText(s,r,Justification::centred,false);
    }
    static String id(int k,int i){const char* n[]={"son","svel","snote","shits"};return n[k]+String(i+1);}
    bool rowShut(int k) const{return proc.isLocked(id(k,0));}
    float raw(const String& s) const{return proc.params.getRawParameterValue(s)->load();}
    float value(int k,int i) const{return raw(id(k,i));}
    void put(const String& s,float v){
        auto* p=proc.params.getParameter(s);
        const float n=p->convertTo0to1(v);
        if(n==p->getValue()) return;
        p->beginChangeGesture();
        p->setValueNotifyingHost(n);
        p->endChangeGesture();
        repaint();
    }
    void put(int k,int i,float v){put(id(k,i),v);}
    void restore(int k,int i){auto* p=proc.params.getParameter(id(k,i));put(k,i,p->convertFrom0to1(p->getDefaultValue()));}
    ArpProcessor& proc;
    panel::Key sync{"SYNC: SONG"},latch{"LATCH"},shuffle{"RANDOM"},reset{"RESET"},close{"DONE"};
    std::array<panel::Dial,6> bars;
    std::array<std::unique_ptr<APVTS::SliderAttachment>,6> links;
    std::unique_ptr<APVTS::ButtonAttachment> latchLink;
    int col=-1,line_=0,held=-1,column=0;
    float from=0,brush=1;
    double seen=-1e9;
};
// The list of presets and everything that can be done with it.
struct PresetBook {
    explicit PresetBook(ArpProcessor& p):proc(p){}
    static constexpr const char* scratch="UNSAVED EDIT";
    std::function<void()> loaded,refresh;
    String message;
    static File fileFor(const String& n){return n.isEmpty()?File():ArpProcessor::presetFolder().getChildFile(n+".arp");}
    StringArray list() const{
        StringArray names{"INIT"};
        names.addArray(ArpProcessor::presetNames());
        if(proc.unsaved!=nullptr) names.add(scratch);
        return names;
    }
    bool onDisk() const{return fileFor(proc.presetName).existsAsFile();}
    void step(int d){
        const auto names=list();
        go(names[(jmax(0,names.indexOf(proc.presetName))+d+names.size())%names.size()]);
    }
    void go(const String& to,bool keepWork=true){
        // Changes that were never saved stay in the list instead of vanishing.
        if(keepWork&&proc.presetName!=scratch&&proc.loadedAs.isNotEmpty()&&to!=scratch&&proc.changedSinceLoad()) proc.unsaved=proc.capture();
        if(to==scratch){if(proc.unsaved==nullptr) return;proc.apply(proc.unsaved.get());}
        else if(to=="INIT"||to.isEmpty()) proc.apply(nullptr);
        else{
            auto xml=XmlDocument::parse(fileFor(to));
            if(xml==nullptr||!xml->hasTagName("ARPPRESET")){say("Can't read "+to);return;}
            proc.apply(xml.get());
        }
        proc.presetName=to.isEmpty()?String("INIT"):to;
        message.clear();
        if(loaded) loaded();
        if(refresh) refresh();
    }
    static String clean(const String& typed){
        const auto n=File::createLegalFileName(typed.trim()).trim();
        return n.equalsIgnoreCase("INIT")||n.equalsIgnoreCase(scratch)?String():n;
    }
    bool save(const String& name){
        const auto file=fileFor(name);
        auto xml=proc.capture();
        if(!file.getParentDirectory().createDirectory()||!xml->writeTo(file)){say("Couldn't save the preset");return false;}
        if(proc.presetName==scratch) proc.unsaved.reset();
        proc.presetName=name;
        proc.loadedAs=xml->toString();
        message.clear();
        if(refresh) refresh();
        return true;
    }
    void remove(){
        // Goes to the recycle bin, so a slip can be undone.
        const auto gone=proc.presetName;
        const int was=jmax(0,list().indexOf(gone));
        if(!fileFor(gone).moveToTrash()){say("Couldn't delete "+gone);return;}
        proc.presetName={};
        go(list()[jmin(was,list().size()-1)],false);
    }
    String freeName() const{int n=1;while(fileFor("Preset "+String(n)).existsAsFile()) ++n;return "Preset "+String(n);}
    String title(){
        if(message.isNotEmpty()) return message;
        if(proc.loadedAs.isEmpty()) proc.loadedAs=proc.capture()->toString();
        return proc.presetName+(proc.presetName!=scratch&&proc.changedSinceLoad()?" *":"");
    }
    void say(const String& s){message=s;until=Time::getMillisecondCounter()+3000;if(refresh) refresh();}
    void tick(){
        if(until!=0&&Time::getMillisecondCounter()>until){until=0;message.clear();if(refresh) refresh();}
        if(++beat%15==0&&refresh) refresh();
    }
    ArpProcessor& proc;
private:
    uint32 until=0;
    int beat=0;
};
// The strip along the top: what this is on the left, the preset on the right.
class TopBar final : public Component {
public:
    TopBar(){
        setInterceptsMouseClicks(false,true);
        addAndMakeVisible(name); name.setBounds(660,0,400,38);
        addAndMakeVisible(save); save.setBounds(556,0,100,38);
        name.size=23; name.arrow=true; save.size=21;
        name.setTooltip("Open the preset browser");
        save.setTooltip("Save these settings as a preset");
    }
    void paint(Graphics& g) override{
        g.setColour(panel::deep.withAlpha(.62f));
        g.fillRoundedRectangle(0.f,3.f,isEffect?136.f:108.f,32.f,5.f);
        panel::text(g,isEffect?"ArpShot Fx":"ArpShot",{12,1,360,38},23,Justification::centredLeft);
    }
    panel::Key name,save{"SAVE"};
};
class PresetPage final : public Component {
public:
    explicit PresetPage(PresetBook& b):book(b){
        panel::Key* keys[]={&save,&init,&folder,&remove,&close};
        const char* tips[]={"Save under the name in the box","Start again from a blank preset","Show the preset files","Move the loaded preset to the recycle bin",""};
        const int w[]={106,72,92,106,82};
        int x=736;
        for(int i=4;i>=0;--i){x-=w[i];keys[i]->setBounds(x,9,w[i],36);keys[i]->size=20;keys[i]->setTooltip(tips[i]);x-=4;addAndMakeVisible(keys[i]);}
        addAndMakeVisible(entry);
        entry.setBounds(118,302,614,32);
        entry.setFont(panel::font(24));
        entry.setInputRestrictions(40);
        entry.setSelectAllWhenFocused(true);
        entry.setIndents(10,3);
        entry.setColour(TextEditor::backgroundColourId,panel::deep);
        entry.setColour(TextEditor::textColourId,panel::white);
        entry.setColour(TextEditor::outlineColourId,panel::pale);
        entry.setColour(TextEditor::focusedOutlineColourId,panel::gold);
        entry.setColour(TextEditor::highlightColourId,panel::lit);
        entry.onReturnKey=[this]{commit();};
        entry.onEscapeKey=[this]{giveAwayKeyboardFocus();};
        entry.onTextChange=[this]{sure=false;save.setButtonText("SAVE");};
        save.onClick=[this]{commit();};
        init.onClick=[this]{book.go("INIT");};
        folder.onClick=[this]{auto f=ArpProcessor::presetFolder();f.createDirectory();f.revealToUser();};
        remove.onClick=[this]{
            if(!book.onDisk()) return;
            if(!removing){removing=true;remove.setButtonText("SURE?");return;}
            book.remove();
        };
        close.onClick=[this]{setVisible(false);};
    }
    void open(bool naming=false){
        at=-1;
        shownName={};
        sync();
        setVisible(true);
        toFront(false);
        if(naming){entry.grabKeyboardFocus();entry.selectAll();}
    }
    void sync(){
        names=book.list();
        const auto now=book.proc.presetName;
        if(now!=shownName){
            // Another preset was loaded: suggest its name and bring it into view.
            shownName=now;
            removing=sure=false;
            save.setButtonText("SAVE");
            remove.setButtonText("DELETE");
            entry.setText(book.onDisk()?now:book.freeName(),false);
            const int row=jmax(0,names.indexOf(now))/2;
            top=jlimit(jmax(0,row-rows+1),row,top);
        }
        top=jlimit(0,jmax(0,(names.size()+1)/2-rows),top);
        remove.setAlpha(book.onDisk()?1.f:.45f);
        repaint();
    }
    void move(int dx,int dy){
        if(at<0) at=jmax(0,names.indexOf(book.proc.presetName));
        else at=jlimit(0,names.size()-1,at+dx+dy*2);
        top=jlimit(jmax(0,at/2-rows+1),at/2,top);
        repaint();
    }
    void confirm(){if(at>=0&&at<names.size()) book.go(names[at]); else move(0,0);}
    void paint(Graphics& g) override{
        using namespace panel;
        page(g,getLocalBounds(),"PRESETS");
        for(int i=top*2;i<jmin(names.size(),(top+rows)*2);++i){
            auto c=cell(i);
            const bool on=names[i]==book.proc.presetName;
            g.setColour(on?lit:i==over?Colour(0xff0f69ad):flat);
            g.fillRect(c);
            g.setColour(on?cyan:line.withAlpha(.7f));
            g.drawRect(c,2);
            text(g,names[i],c.reduced(12,0),21,Justification::centredLeft,names[i]==PresetBook::scratch?gold:white);
            if(i==at){g.setColour(gold);g.drawRect(c.expanded(2),3);}
        }
        const int all=(names.size()+1)/2;
        if(all>rows){
            Rectangle<float> rail(730,54,8,238);
            well(g,rail,4);
            g.setColour(lit.brighter(.3f));
            g.fillRoundedRectangle(rail.withTop(rail.getY()+rail.getHeight()*(float)top/(float)all).withHeight(rail.getHeight()*(float)rows/(float)all),4);
        }
        text(g,"NAME",{20,302,90,32},20,Justification::centredLeft,cyan);
    }
    void mouseMove(const MouseEvent& e) override{const int n=find(e.getPosition());if(n!=over){over=n;repaint();}}
    void mouseExit(const MouseEvent&) override{over=-1;repaint();}
    void mouseDown(const MouseEvent& e) override{const int n=find(e.getPosition());if(n>=0) book.go(names[n]);}
    void mouseWheelMove(const MouseEvent&,const MouseWheelDetails& d) override{
        if(d.deltaY==0) return;
        top=jlimit(0,jmax(0,(names.size()+1)/2-rows),top+(d.deltaY>0?-1:1));
        repaint();
    }
    void commit(){
        const auto wanted=PresetBook::clean(entry.getText());
        if(wanted.isEmpty()){book.say("Pick another name");return;}
        if(PresetBook::fileFor(wanted).existsAsFile()&&wanted!=book.proc.presetName&&!sure){sure=true;save.setButtonText("REPLACE?");return;}
        giveAwayKeyboardFocus();
        shownName={};
        if(book.save(wanted)) sync();
    }
    TextEditor entry;
private:
    static constexpr int rows=6;
    Rectangle<int> cell(int i) const{return {18+(i%2)*356,54+(i/2-top)*40,350,36};}
    int find(juce::Point<int> p) const{for(int i=top*2;i<jmin(names.size(),(top+rows)*2);++i) if(cell(i).contains(p)) return i;return -1;}
    PresetBook& book;
    StringArray names;
    String shownName;
    panel::Key save{"SAVE"},init{"INIT"},folder{"FOLDER"},remove{"DELETE"},close{"DONE"};
    bool removing=false,sure=false;
    int top=0,at=-1,over=-1;
};
// The ridged slider on the console's right edge. A nudge right is the next preset, left the one before.
class SideSwitch final : public Component, public SettableTooltipClient, private Timer {
public:
    std::function<void(int)> turned;
    const Image* shell=nullptr;
    Colour body;
    SideSwitch(){
        setMouseCursor(MouseCursor::PointingHandCursor);
        setWantsKeyboardFocus(false);
        setTooltip("Presets: click or push right for the next one, right-click or push left for the one before");
    }
    void nudge(int d){push=2.6f*(float)d;startTimerHz(60);}
    void paint(Graphics& g) override{
        // Drawn along the edge of the body, then the body goes over its inner half.
        const auto top=at(0.f),bottom=at(1.f);
        const float length=top.getDistanceFrom(bottom),angle=std::atan2(bottom.x-top.x,bottom.y-top.y);
        g.saveState();
        g.addTransform(AffineTransform::rotation(-angle).translated(top.x+slide*out.x,top.y+slide*out.y));
        Path shape;
        shape.addRoundedRectangle(-8.f,0.f,8.f+depth,length,2.2f);
        g.setColour(Colour(0x80000000));
        g.fillPath(shape,AffineTransform::translation(.5f,.9f));
        g.setGradientFill(ColourGradient(body.brighter(.35f),0,0,body.darker(.75f),depth,0,false));
        g.fillPath(shape);
        for(float y=3.2f;y<length-2;y+=3.1f){
            g.setColour(Colour(0xb0000000)); g.fillRect(0.f,y,depth-.4f,1.1f);
            g.setColour(Colours::white.withAlpha(.38f)); g.fillRect(0.f,y+1.1f,depth-.6f,.5f);
        }
        g.setColour(Colour(0xc0101318));
        g.strokePath(shape,PathStrokeType(.55f));
        if(isMouseOverOrDragging()){g.setColour(panel::cyan.withAlpha(.9f));g.strokePath(shape,PathStrokeType(1.f));}
        g.restoreState();
        if(shell!=nullptr){
            g.setOpacity(1.f);
            g.setImageResamplingQuality(Graphics::highResamplingQuality);
            g.drawImage(*shell,Rectangle<float>(20,27,650,276).translated(-(float)getX(),-(float)getY()));
        }
    }
    bool hitTest(int x,int y) override{
        juce::Point<float> on;
        return Line<float>(at(0.f),at(1.f)).getDistanceFromPoint({(float)x,(float)y},on)<9;
    }
    void mouseEnter(const MouseEvent&) override{repaint();}
    void mouseExit(const MouseEvent&) override{repaint();}
    void mouseDrag(const MouseEvent& e) override{
        const float x=(float)e.getDistanceFromDragStartX();
        stopTimer();
        push=0;
        slide=jlimit(-2.6f,2.6f,x*.4f);
        repaint();
        if(!fired&&std::abs(x)>5){fired=true;if(turned) turned(x>0?1:-1);}
    }
    void mouseUp(const MouseEvent& e) override{
        if(!fired&&contains(e.getPosition())){const int d=e.mods.isPopupMenu()?-1:1;nudge(d);if(turned) turned(d);}
        fired=false;
        startTimerHz(60);
    }
    void mouseWheelMove(const MouseEvent&,const MouseWheelDetails& d) override{
        const auto now=Time::getMillisecondCounter();
        if(d.deltaY==0||now-last<140) return;
        last=now;
        const int n=d.deltaY>0?-1:1;
        nudge(n);
        if(turned) turned(n);
    }
private:
    static constexpr float depth=4.6f;
    static constexpr juce::Point<float> out{.949f,.317f};
    // Along the body's edge, from beside POWER to below HOLD.
    juce::Point<float> at(float t) const{return juce::Point<float>(659.3f-8.3f*t,214.8f+25.4f*t)-getPosition().toFloat();}
    void timerCallback() override{
        slide+=(push-slide)*.45f;
        if(std::abs(push-slide)<.25f) push=0;
        if(push==0&&std::abs(slide)<.03f){slide=0;stopTimer();}
        repaint();
    }
    float slide=0,push=0;
    bool fired=false;
    uint32 last=0;
};
// A real console button: invisible until hovered or pressed.
struct Pad final : Button {
    Pad():Button({}){setWantsKeyboardFocus(false);setMouseClickGrabsKeyboardFocus(false);setMouseCursor(MouseCursor::PointingHandCursor);}
    float corner=99;
    bool lit=false;
    void paintButton(Graphics& g,bool over,bool down) override{
        auto r=getLocalBounds().toFloat().reduced(1);
        const float c=jmin(corner,r.getHeight()*.5f);
        if(down){g.setColour(Colour(0x55000000));g.fillRoundedRectangle(r,c);}
        if(over||down||lit){
            g.setColour(panel::cyan.withAlpha(lit?.28f:.12f));
            g.fillRoundedRectangle(r,c);
            g.setColour(panel::cyan.withAlpha(lit||down?1.f:.7f));
            g.drawRoundedRectangle(r,c,1.2f);
        }
    }
    bool hitTest(int x,int y) override{
        return corner<50||Path(outline()).contains((float)x,(float)y);
    }
private:
    Path outline() const{Path p;auto r=getLocalBounds().toFloat();p.addRoundedRectangle(r,r.getHeight()*.5f);return p;}
};
struct Stick final : Component, SettableTooltipClient {
    const Image* shell=nullptr;
    juce::Point<float> lean;
    static constexpr float radius=22.5f;
    Stick(){setMouseCursor(MouseCursor::DraggingHandCursor);setWantsKeyboardFocus(false);}
    void paint(Graphics& g) override{
        auto c=getLocalBounds().toFloat().getCentre();
        auto ring=Rectangle<float>(radius*2,radius*2).withCentre(c);
        if(lean!=juce::Point<float>()&&shell!=nullptr){
            g.setColour(Colour(0xff0c0f15));
            g.fillEllipse(ring);
            Path clip;
            clip.addEllipse(ring+lean);
            Graphics::ScopedSaveState save(g);
            g.reduceClipRegion(clip);
            g.setOpacity(1.f);
            g.drawImage(*shell,Rectangle<float>(20,27,650,276).translated(-(float)getX(),-(float)getY())+lean);
        }
        if(isMouseOverOrDragging()){g.setColour(panel::cyan.withAlpha(.7f));g.drawEllipse(ring+lean,1.2f);}
    }
    void mouseEnter(const MouseEvent&) override{repaint();}
    void mouseExit(const MouseEvent&) override{repaint();}
    void mouseDrag(const MouseEvent& e) override{
        auto d=e.getOffsetFromDragStart().toFloat()*.4f;
        const float far=d.getDistanceFromOrigin();
        lean=far>6?d*(6/far):d;
        repaint();
    }
    void mouseUp(const MouseEvent&) override{lean={};repaint();}
    // -1..1, up and right are positive.
    float push() const{return jlimit(-1.f,1.f,(std::abs(lean.x)>std::abs(lean.y)?lean.x:-lean.y)/6.f);}
};
struct Cursor final : Component {
    bool adjusting=false;
    Cursor(){setInterceptsMouseClicks(false,false);}
    void paint(Graphics& g) override{
        g.setColour(adjusting?Colour(0xffffd25a):panel::cyan);
        g.drawRoundedRectangle(getLocalBounds().toFloat().reduced(2),7,4);
    }
};
// Rolls every setting that is not locked and hands back what was there before.
inline std::vector<std::pair<String,float>> rollEverything(ArpProcessor& proc,int part=0){   // 1: the arp itself, 2: everything that shapes the sound
    auto& r=Random::getSystemRandom();
    std::vector<std::pair<String,float>> before;
    auto put=[&](const String& id,float v){
        if(proc.isLocked(id)) return;
        auto* q=proc.params.getParameter(id);
        before.emplace_back(id,q->getValue());
        q->beginChangeGesture();
        q->setValueNotifyingHost(q->convertTo0to1(v));
        q->endChangeGesture();
    };
    if(part!=2){
    int pattern=r.nextInt(patternNames.size()-1);
    put("pattern",(float)(pattern>=pOff?pattern+1:pattern));
    const int rates[]={1,2,3,3,3,4,5,11};
    put("rate",(float)rates[r.nextInt(8)]);
    put("mode",(float)r.nextInt(3));
    put("octaves",(float)(1+r.nextInt(4)));
    put("gate",.25f+.75f*r.nextFloat());
    put("swing",r.nextInt(2)?.4f*r.nextFloat():0.f);
    put("attack",r.nextInt(3)?1.f+8.f*r.nextFloat():60.f*r.nextFloat()+1.f);
    put("release",30.f+700.f*juce::square(r.nextFloat()));
    put("glide",r.nextInt(2)?180.f*r.nextFloat():0.f);
    put("slide",.1f+1.9f*r.nextFloat());
    put("gain",.6f+.3f*r.nextFloat());
    }
    if(part!=1){
    for(auto& k:fxKnobs) put(k.id,rollKnob(k,r));
    for(auto& k:chaosKnobs) put(k.id,rollKnob(k,r));
    for(int slot=1;slot<=proc.slotCount();++slot){
        put("vol"+String(slot),.65f+.45f*r.nextFloat());
        for(auto& k:soundKnobs) put(k.id+String(slot),rollKnob(k,r));
    }
    }
    if(part==2) return before;
    const int lengths[]={16,16,16,8,12,7,5};
    put("steps",(float)lengths[r.nextInt(7)]);
    put("chance",r.nextInt(2)?100.f:(float)(70+r.nextInt(31)));
    put("human",(float)r.nextInt(45));
    const int notes[]={0,0,0,0,0,0,12,12,-12,7,5,3};
    for(int i=1;i<=maxSteps;++i){
        const String n(i);
        put("son"+n,i==1||r.nextFloat()<.8f?1.f:0.f);
        put("svel"+n,(float)(50+r.nextInt(51)));
        put("snote"+n,(float)notes[r.nextInt(12)]);
        put("shits"+n,r.nextFloat()<.14f?(float)(2+r.nextInt(3)):1.f);
    }
    return before;
}
class ArpEditor final : public AudioProcessorEditor, public FileDragAndDropTarget, private Timer {
    ArpProcessor& proc;
public:
    explicit ArpEditor(ArpProcessor& p):AudioProcessorEditor(p),proc(p),
        photo(ImageCache::getFromMemory(BinaryData::Screen_jpg,BinaryData::Screen_jpgSize)){
        setLookAndFeel(&look);
        addAndMakeVisible(surface);
        surface.setInterceptsMouseClicks(false,true);
        const char* ids[]={"octaves","gate","swing","attack","release","glide","slide","gain"};
                const int y[]={166,205,267,305,359,398};
        for(int i=0;i<14;++i){
            auto& d=dials[i];
            auto* param=p.params.getParameter(i<8?String(ids[i]):slotParam(i,0));
            d.setName(param->getName(32));
            d.initial=param->convertFrom0to1(param->getDefaultValue());
            d.bar=i>=8;
            d.root=d.bar && i%2==0;
            d.integer=i==0;
            d.setSliderStyle(d.bar?Slider::LinearHorizontal:Slider::RotaryHorizontalVerticalDrag);
            d.setTextBoxStyle(Slider::NoTextBox,false,0,0);
            d.setMouseCursor(d.bar?MouseCursor::LeftRightResizeCursor:MouseCursor::UpDownResizeCursor);
            surface.addAndMakeVisible(d);
            if(d.bar) d.setBounds(1072,y[i-8],188,36);
            else{
                static const char* labels[]={"OCTAVES","GATE","SWING","ATTACK","RELEASE","GLIDE","SLIDE","GAIN"};
                d.label=labels[i];
                d.setBounds(380+i*130,519,122,168);
            }
            if(i<8) sliders[i]=std::make_unique<APVTS::SliderAttachment>(p.params,ids[i],d);
            d.setDoubleClickReturnValue(true,d.initial);
            if(i<8) d.allowLock(p,ids[i]);
        }
        const char* boxIds[]={"rate","pattern","mode"};
        const int starts[]={529,772,1035},widths[]={220,237,242};
        for(int i=0;i<3;++i){
            auto& b=menus[i];
            auto* param=p.params.getParameter(boxIds[i]);
            b.setName(param->getName(32));
            b.allowLock(p,boxIds[i]);
            b.initial=i==0?4:1;
            // Item ids follow the parameter; the list itself runs in a more useful order.
            const auto names=param->getAllValueStrings();
            static const std::vector<int> order[]={{6,7,8,9,0,11,10,1,2,3,4,5,12},
                {pOff,-1,pGlitch,pDrunk,pSpiral,pFractal,pBounce,pCascade,pStrum,pWaterfall,pRiser,pSwarm,-1,pUp,pDown,pUpDown,pAltUp,pAltDown,pPop,pPop2,pConverge,pPlayed,-1,pRandom,pCrazy,-1,pChordgate,pStack,pRoot},{0,1,2}};
            for(int k:order[i]) if(k<0) b.addSeparator(); else b.addItem(names[k],k+1);
            surface.addAndMakeVisible(b);
            b.setBounds(starts[i],458,widths[i],48);
            boxes[i]=std::make_unique<ParameterAttachment>(*param,[&b](float v){
                b.setSelectedId(roundToInt(v)+1,dontSendNotification);b.repaint();});
            b.onChange=[this,&b,i]{boxes[i]->setValueAsCompleteGesture((float)(b.getSelectedId()-1));b.repaint();};
            boxes[i]->sendInitialUpdate();
        }
        for(int i=0;i<3;++i){
            auto& k=editKeys[i];
            k.setButtonText("EDIT");
            k.size=21;
            surface.addChildComponent(k);
            k.setBounds(968,168+92*i,86,32);
            k.onClick=[this,i]{closePages();edit.open(first+i);};
        }
        surface.addChildComponent(edit);
        edit.setBounds(526,160,750,346);
        for(int i=0;i<3;++i){
            auto& k=muteKeys[i];
            k.setButtonText("M");
            k.size=20;
            k.setClickingTogglesState(true);
            k.setTooltip("Mute this oneshot");
            surface.addChildComponent(k);
            k.setBounds(924,168+92*i,42,32);
            k.toBehind(&edit);
        }
        tabs={&theme,&settingsKey,&arpKey,&fxKey,&chaosKey,&lockKey};
        StringArray titles{"THEME","SETTINGS","ARP","FX","CHAOS","LOCK"};
        if(isEffect){tabs.insert(tabs.begin()+2,&inputKey);titles.insert(2,"INPUT");}
        tabs.push_back(&dice);
        titles.add("DICE");
        const int count=(int)tabs.size()-1;
        for(int i=0;i<=count;++i){
            auto& k=*tabs[(size_t)i];
            k.setButtonText(titles[i]);
            k.size=i<count?(isEffect?20.f:22.f):23.f;
            surface.addAndMakeVisible(k);
            if(i<count) k.setBounds(368,158+i*290/count,150,290/count-3);
            else k.setBounds(368,458,150,48);
        }
        lockKey.tint=panel::gold;
        lockKey.setTooltip("Click settings to lock them. DICE, RANDOM and presets skip locked ones. Right-click here to unlock all.");
        lockKey.onClick=[this]{proc.lockMode=!proc.lockMode;lockKey.setToggleState(proc.lockMode,dontSendNotification);surface.repaint();};
        lockKey.onRight=[this]{proc.clearLocks();surface.repaint();};
        lockKey.setToggleState(proc.lockMode,dontSendNotification);
        if(inputPage!=nullptr){
            surface.addChildComponent(*inputPage);
            inputPage->setBounds(526,160,750,346);
            inputPage->note="LIVE follows the track    CATCH repeats each hit    FREEZE holds the sound";
            inputKey.tint=Colour(0xff7dffb2);
            inputKey.onClick=[this]{showPage(*inputPage);};
        }
        theme.arrow=true;
        chaosKey.tint=dice.tint=Colour(0xffff6fb4);
        dice.setTooltip("Roll every knob, menu and step that isn't locked. Right-click to go back.");
        theme.onClick=[this]{themes.setVisible(true);themes.toFront(false);};
        settingsKey.onClick=[this]{showSettings();};
        arpKey.onClick=[this]{showArp();};
        fxKey.onClick=[this]{showPage(fxPage);};
        chaosKey.onClick=[this]{showPage(chaosPage);};
        dice.onClick=[this]{rollDice();};
        dice.onRight=[this]{undoDice();};
        surface.addAndMakeVisible(topBar);
        topBar.setBounds(368,115,1060,38);
        tabs.push_back(&topBar.save);
        tabs.push_back(&topBar.name);
        topBar.name.onClick=[this]{const bool open=presetPage.isVisible();closePages();if(!open) presetPage.open();};
        topBar.save.onClick=[this]{closePages();presetPage.open(true);};
        surface.addChildComponent(presetPage);
        presetPage.setBounds(526,160,750,346);
        presets.loaded=[this]{edit.shut();surface.repaint();repaint();};
        presets.refresh=[this]{topBar.name.setButtonText(presets.title());if(presetPage.isVisible()) presetPage.sync();};
        presets.refresh();
        surface.addAndMakeVisible(pad);
        pad.setBounds(1288,157,140,180);
        surface.addAndMakeVisible(meter);
        meter.setBounds(1288,343,140,164);
        surface.addChildComponent(cursor);
        cursor.toBehind(&edit);
        surface.addChildComponent(settings);
        settings.setBounds(526,160,750,346);
        for(auto* page:{&fxPage,&chaosPage}){surface.addChildComponent(*page);page->setBounds(526,160,750,346);}
        surface.addChildComponent(arp);
        arp.setBounds(526,160,750,292);
        settings.changed=[this]{repaint();};
        settings.resize=[this](int i){const int w[]={910,1300,1690};setSize(w[i],w[i]*276/650);};
        settings.resetKnobs=[this]{for(auto& d:dials) if(!d.bar&&!d.shut()) d.setValue(d.initial,sendNotificationSync);};
        surface.addChildComponent(themes);
        themes.setBounds(0,0,1735,906);
        themes.pick=settings.pick=[this](int i){
            proc.finish.store(i);
            syncFinish();
            proc.updateHostDisplay(AudioProcessorListener::ChangeDetails().withNonParameterStateChanged(true));
        };
        buildConsole();
        syncFinish();
        setResizable(true,true);
        setResizeLimits(780,331,2080,883);
        if(auto* c=getConstrainer()) c->setFixedAspectRatio(650./276.);
        const int saved=proc.editorWidth.load();
        setSize(saved,roundToInt(saved*276./650.));
        ready=true;
        scrollTo(0);
        startTimerHz(30);
    }
    ~ArpEditor() override {stopTimer();proc.running=false;proc.previewRequest=-2;setLookAndFeel(nullptr);}
    AffineTransform view() const{
        // The body fills the window: only its own 650 x 276 box is shown.
        float k=jmin(getWidth()/650.f,getHeight()/276.f);
        return AffineTransform::translation(-20.f,-27.f).scaled(k).translated((getWidth()-650*k)*.5f,(getHeight()-276*k)*.5f);
    }
    AffineTransform lcd() const{
        // Same mapping for the bitmap, child widgets and file drop coordinates.
        return AffineTransform::translation(-358.f,-110.f).scaled(366.f/1080.f,203.f/586.f)
            .translated(161.f,45.f).followedBy(view());
    }
    void resized() override{
        surface.setBounds(0,0,1735,906);
        surface.setTransform(lcd());
        console.setBounds(0,0,690,330);
        console.setTransform(view());
        backdrop=Image();
        if(ready) proc.editorWidth.store(getWidth());
    }
    // Everything that doesn't move is drawn once per size and theme.
    void drawBackdrop(Graphics& g){
        const Colour body(finishArt::finishes[current].body),print(finishArt::finishes[current].ink);
        g.setImageResamplingQuality(Graphics::highResamplingQuality);
        g.addTransform(view());
        g.setGradientFill(ColourGradient(Colour(0xff2a303c).interpolatedWith(body,.16f),345,60,Colour(0xff090b10),345,330,true));
        g.fillRect(0,0,690,330);
        g.setOpacity(1.f);
        g.drawImage(shell,Rectangle<float>(20,27,650,276));
        // lettering that was too soft in the photo
        struct Mark{const char* s;float x,y,size;};
        for(auto& m:{Mark{"POWER",625.f,204.7f,8.2f},Mark{"HOLD",617.5f,233.5f,8.2f},Mark{"VOL",231.f,269.4f,7.6f},Mark{"SELECT",480.5f,270.f,7.6f},Mark{"START",522.3f,270.f,7.6f}}){
            g.setFont(panel::font(m.size));
            g.setColour(print);
            g.drawText(m.s,Rectangle<float>(50,12).withCentre({m.x,m.y}),Justification::centred,false);
        }
        // screen: recessed rim, black glass border, picture
        Rectangle<float> glass(156.5f,41.f,375,211);
        g.setGradientFill(ColourGradient(Colours::black.withAlpha(.55f),0,glass.getY(),Colours::white.withAlpha(.35f),0,glass.getBottom(),false));
        g.drawRoundedRectangle(glass.expanded(.9f),4.6f,1.6f);
        g.setGradientFill(ColourGradient(Colour(0xff1b1f29),0,glass.getY(),Colour(0xff05060a),0,glass.getBottom(),false));
        g.fillRoundedRectangle(glass,4);
        g.setGradientFill(ColourGradient(Colours::white.withAlpha(.35f),0,glass.getY(),Colours::white.withAlpha(0.f),0,glass.getY()+30,false));
        g.drawRoundedRectangle(glass.reduced(.5f),4,.6f);
        g.setColour(Colours::black);
        g.fillRect(160.3f,44.3f,367.4f,204.4f);
        g.addTransform(AffineTransform::translation(-358.f,-110.f).scaled(366.f/1080.f,203.f/586.f).translated(161.f,45.f));
        g.setOpacity(1.f);
        g.drawImage(photo,Rectangle<float>(358,110,1080,586));
        using namespace panel;
        plate(g,{523,157,756,291},13,Colour(0x8c0a5a9f),Colour(0x8c052e67),line.withAlpha(.8f),9);
        plate(g,{368,514,1060,177},14,Colour(0x8c0a5a9f),Colour(0x9405315f),line.withAlpha(.55f),9);
    }
    void paint(Graphics& g) override{
        const float scale=jlimit(1.f,3.f,g.getInternalContext().getPhysicalPixelScaleFactor());
        if(backdrop.isNull()||backdropScale!=scale){
            backdropScale=scale;
            backdrop=Image(Image::RGB,roundToInt(getWidth()*scale),roundToInt(getHeight()*scale),true);
            Graphics b(backdrop);
            b.addTransform(AffineTransform::scale(scale));
            drawBackdrop(b);
        }
        g.setOpacity(1.f);
        g.drawImage(backdrop,getLocalBounds().toFloat());
        using namespace panel;
        g.addTransform(lcd());
        g.reduceClipRegion(Rectangle<int>(358,110,1080,586));
        if(shown>3){
            well(g,rail().toFloat(),4);
            g.setColour(Colour(0xff8fe0f2));
            g.fillRoundedRectangle(rail().toFloat().withTop(rail().getY()+(float)first/shown*rail().getHeight())
                .withHeight(3.f/shown*rail().getHeight()).reduced(1.5f),3);
        }
        for(int k=0;k<jmin(3,shown);++k){
            const int i=first+k;
            auto r=row(k);
            std::vector<float> peaks;
            String name;
            proc.getDisplay(i,peaks,name);
            const bool muted=value("mute",i)>.5f;
            const auto cell=r.toFloat().reduced(5,4);
            if(notice[i].isNotEmpty()||(name.isNotEmpty()&&proc.isMissing(i))){
                well(g,cell,9);
                text(g,notice[i].isNotEmpty()?notice[i]:"Missing: "+name,r.reduced(15,0),22,Justification::centred,gold);
            }else if(name.isNotEmpty()){
                const double p0=value("start",i),p1=value("end",i);
                well(g,cell,9);
                text(g,ArpProcessor::liveSlot(i)?name+"   "+sourceNames[(int)proc.params.getRawParameterValue("insrc")->load()]:String(i+1)+"  "+name,r.withHeight(44).withTrimmedRight(140).withTrimmedLeft(20),22,Justification::centredLeft,white.withAlpha(muted?.45f:1.f));
                const float step=490.f/jmax(1,(int)peaks.size()),cy=(float)r.getY()+62;
                for(size_t n=0;n<peaks.size();++n){
                    const float h=jmin(1.f,peaks[n])*20+.6f,x=551+step*(float)n;
                    const double at=n/(double)peaks.size();
                    if(!muted&&at>=jmin(p0,p1)&&at<=jmax(p0,p1)) g.setGradientFill(ColourGradient(Colour(0xffffffff),x,cy-20,Colour(0xff7fdcf0),x,cy+20,false));
                    else g.setColour(Colour(0xff1f6ca6));
                    g.fillRect(x,cy-h,step+.1f,h*2);
                }
            }else{
                well(g,cell,9);
                Path dash,out;
                dash.addRoundedRectangle(cell.reduced(7),6);
                const float gaps[]={9,7};
                PathStrokeType(1.6f).createDashedStroke(out,dash,gaps,2);
                g.setColour(line.withAlpha(.45f));
                g.fillPath(out);
                text(g,"SLOT "+String(i+1)+"   drop a oneshot or click",r,23,Justification::centred,white.withAlpha(.85f));
            }
            if(i==hover){
                g.setColour(cyan.withAlpha(.8f));
                g.drawRoundedRectangle(cell,9,2);
            }
        }
    }
    void paintOverChildren(Graphics& g) override{
        // Fine LCD lines, kept on whole pixels so they stay even at any size.
        const auto lcdArea=Rectangle<float>(161,45,366,203).transformedBy(view()).getSmallestIntegerContainer();
        const auto dirty=g.getClipBounds().getIntersection(lcdArea);
        g.setColour(Colour(0x1a000814));
        for(int y=lcdArea.getY()+((dirty.getY()-lcdArea.getY())/3)*3;y<dirty.getBottom();y+=3)
            if(y>=lcdArea.getY()) g.fillRect(dirty.getX(),y,dirty.getWidth(),1);
        g.addTransform(view());
        const float dim=1.f-proc.brightness.load();
        const Rectangle<float> screen(161,45,366,203);
        if(dim>0){g.setColour(Colours::black.withAlpha(dim));g.fillRect(screen);}
        // glass: a faint diagonal reflection and shaded edges
        Path sheen;
        sheen.startNewSubPath(161,45); sheen.lineTo(322,45); sheen.lineTo(236,248); sheen.lineTo(161,248); sheen.closeSubPath();
        g.setGradientFill(ColourGradient(Colours::white.withAlpha(.075f),180,45,Colours::white.withAlpha(.012f),250,248,false));
        g.fillPath(sheen);
        g.setGradientFill(ColourGradient(Colours::black.withAlpha(.45f),0,45,Colours::transparentBlack,0,50,false));
        g.fillRect(screen.withHeight(5));
        g.setGradientFill(ColourGradient(Colours::black.withAlpha(.35f),161,0,Colours::transparentBlack,165,0,false));
        g.fillRect(screen.withWidth(4));
    }
    void mouseMove(const MouseEvent& e) override{highlight(slotAt(e.x,e.y));}
    void mouseExit(const MouseEvent&) override{highlight(-1);}
    void mouseWheelMove(const MouseEvent&,const MouseWheelDetails& d) override{
        if(shown<=3||d.deltaY==0) return;
        const auto now=Time::getMillisecondCounter();
        if(now-lastWheel<60) return;
        lastWheel=now;
        scrollTo(first+(d.deltaY>0?-1:1));
    }
    void mouseDown(const MouseEvent& e) override{onRail=shown>3&&rail().expanded(8,0).contains(surface.getLocalPoint(this,e.getPosition()));mouseDrag(e);}
    void mouseDrag(const MouseEvent& e) override{
        if(!onRail) return;
        const int y=surface.getLocalPoint(this,e.getPosition()).y;
        scrollTo(roundToInt((float)(y-rail().getY())/rail().getHeight()*shown-1.5f));
    }
    void mouseUp(const MouseEvent& e) override{
        if(onRail){onRail=false;return;}
        int slot=slotAt(e.x,e.y);
        if(slot<0) return;
        if(e.mods.isPopupMenu()&&!ArpProcessor::liveSlot(slot)){proc.clearSlot(slot);repaint();return;}
        browse(slot);
    }
    void browse(int slot){
        if(ArpProcessor::liveSlot(slot)){showPage(*inputPage);return;}
        chooser=std::make_unique<FileChooser>("Pick a oneshot",lastFolder(),"*.wav;*.aif;*.aiff;*.mp3;*.flac;*.ogg");
        chooser->launchAsync(FileBrowserComponent::openMode|FileBrowserComponent::canSelectFiles,
            [safe=Component::SafePointer<ArpEditor>(this),slot](const FileChooser& c){
                if(safe!=nullptr && c.getResult().existsAsFile()) safe->take(slot,c.getResult());
            });
    }
    bool isInterestedInFileDrag(const StringArray& files) override{
        for(auto& f:files) if(File(f).hasFileExtension("wav;aif;aiff;mp3;flac;ogg")) return true;
        return false;
    }
    void fileDragMove(const StringArray&,int x,int y) override{highlight(slotAt(x,y));}
    void fileDragExit(const StringArray&) override{highlight(-1);}
    void filesDropped(const StringArray& files,int x,int y) override{
        highlight(-1);
        themes.setVisible(false);
        if(edit.slot>=0&&!ArpProcessor::liveSlot(edit.slot)){take(edit.slot,File(files[0]));return;}
        int slot=slotAt(x,y);
        if(slot<0) return;
        if(ArpProcessor::liveSlot(slot)) ++slot;  // the input keeps its slot, files go below it
        for(auto& f:files){
            if(slot>=maxSlots) break;
            // Dropping more files than there are slots adds slots for them.
            if(slot>=proc.slotCount()) setSlots(slot+1);
            take(slot++,File(f));
        }
    }
private:
    static Rectangle<int> rail(){return {1264,167,10,270};}
    // Dials 8 to 13 show the note and volume of the three slots in view.
    String slotParam(int dial,int top) const{
        const int slot=top+(dial-8)/2;
        return dial%2==0?rootId(slot):"vol"+String(slot+1);
    }
    void setSlots(int n){
        auto* p=proc.params.getParameter("slots");
        p->beginChangeGesture();
        p->setValueNotifyingHost(p->convertTo0to1((float)n));
        p->endChangeGesture();
    }
    void scrollTo(int top){
        const int count=proc.slotCount();
        top=jlimit(0,jmax(0,count-3),top);
        if(top==first&&count==shown&&sliders[8]!=nullptr) return;
        first=top;
        shown=count;
        hover=-1;
        for(int i=8;i<14;++i){
            auto& d=dials[i];
            sliders[i].reset();
            d.setVisible((i-8)/2<count);
            d.setBounds(1070,std::array<int,6>{169,209,261,301,353,393}[(size_t)i-8],186,37);
            const auto id=slotParam(i,first);
            d.setName(proc.params.getParameter(id)->getName(32));
            d.allowLock(proc,id);
            sliders[i]=std::make_unique<APVTS::SliderAttachment>(proc.params,id,d);
            d.setDoubleClickReturnValue(true,d.initial);
        }
        for(int i=0;i<3;++i){
            muteLinks[i].reset();
            muteLinks[i]=std::make_unique<APVTS::ButtonAttachment>(proc.params,"mute"+String(jmin(maxSlots,first+i+1)),muteKeys[i]);
        }
        if(at>=0&&!reachable(at)){at=-1;adjusting=false;cursor.setVisible(false);}
        if(edit.slot>=count) edit.shut();
        syncSlots();
        repaint();
    }
    bool reachable(int i) const{return i<3?i<shown:i>=11&&i<17?(i-11)/2<shown:true;}
    static Rectangle<int> row(int i){return {530,163+92*i,532,92};}
    int slotAt(int x,int y) const{
        auto p=surface.getLocalPoint(this,juce::Point<int>(x,y));
        for(int i=0;i<jmin(3,shown);++i) if(row(i).contains(p)) return first+i;
        return -1;
    }
    void highlight(int i){
        if(i==hover) return;
        hover=i;
        setMouseCursor(i<0?MouseCursor::NormalCursor:MouseCursor::PointingHandCursor);
        repaint();
    }
    void syncFinish(){
        int next=proc.finish.load();
        if(current==next) return;
        current=next;
        shell=finishArt::makeShell(current);
        backdrop=Image();
        presetSwitch.body=Colour(finishArt::finishes[current].body);
        presetSwitch.repaint();
        themes.current=current;
        themes.repaint();
        settings.repaint();
        repaint();
    }
    enum {up,down,left,right,triangle,square,circle,cross,home,volDown,volUp,display,note,select,start,padCount};
    void buildConsole(){
        addAndMakeVisible(console);
        console.setInterceptsMouseClicks(false,true);
        // Left, top, right, bottom on the 690 x 330 layout.
        static const float spots[padCount][4]={{79,91.5f,110.6f,130},{78.4f,148.6f,111.5f,186.5f},{47,123.4f,85.5f,156},{105,122,143.3f,155.3f},
            {579.8f,86,614.3f,120.5f},{541.8f,122.7f,576.3f,157.2f},{617.4f,122.7f,652,157.2f},{579.8f,158.8f,614.3f,193.3f},
            {144.3f,261,180.6f,277.6f},{199.7f,262.4f,220,277.6f},{242,262.4f,262.7f,277.6f},{402,263,422.4f,277.6f},{431,263,451.3f,277.6f},
            {462.4f,261.8f,499,279.2f},{504.3f,261.8f,540.7f,279.2f}};
        static const char* tips[]={"Up","Down","Left","Right","Triangle: reset the selected control","Square: edit the selected sample",
            "Circle: back","Cross: adjust the selected control, or load or edit a sample","Home: settings, or close the open page","Volume down","Volume up","Screen brightness",
            "Hear the selected sample","Select: next pattern","Start: play or stop a test chord"};
        for(int i=0;i<padCount;++i){
            auto& p=pads[i];
            console.addAndMakeVisible(p);
            p.setBounds(Rectangle<float>::leftTopRightBottom(spots[i][0],spots[i][1],spots[i][2],spots[i][3]).toNearestInt());
            p.setTitle(tips[i]);
            p.setTooltip(tips[i]);
            if(i<=right) p.corner=8;
            if(i<=right||i==volDown||i==volUp) p.setRepeatSpeed(350,70);
            p.onClick=[this,i]{pressed(i);};
        }
        console.addAndMakeVisible(presetSwitch);
        presetSwitch.setBounds(638,206,32,44);
        presetSwitch.shell=&shell;
        presetSwitch.turned=[this](int d){presets.step(d);};
        console.addAndMakeVisible(stick);
        stick.setBounds(Rectangle<float>(60,60).withCentre({96.4f,222.4f}).toNearestInt());
        stick.shell=&shell;
        stick.setTooltip("Stick: push to change the selected control");
    }
    void closePages(){
        for(Component* c:std::initializer_list<Component*>{&arp,&settings,&fxPage,&chaosPage,&themes,&presetPage,inputPage.get()}) if(c!=nullptr) c->setVisible(false);
        edit.shut();
    }
    void showPage(KnobPage& page){const bool open=page.isVisible();closePages();if(!open) page.open();}
    void rollDice(){before=rollEverything(proc);}
    void undoDice(){
        for(auto& b:before){auto* q=proc.params.getParameter(b.first);q->beginChangeGesture();q->setValueNotifyingHost(b.second);q->endChangeGesture();}
        before.clear();
    }
    void showSettings(){
        const bool open=settings.isVisible();
        closePages();
        if(open) settings.setVisible(false); else settings.open();
    }
    void showArp(){
        const bool open=arp.isVisible();
        closePages();
        if(open) arp.setVisible(false); else arp.open();
    }
    // Everything the D-pad can land on: 0-2 slots, 3-16 dials, 17-19 menus, 20 theme, 21 to 25 the other tabs.
    Component* target(int i){
        if(i>=3&&i<17) return &dials[i-3];
        if(i>=17&&i<20) return &menus[i-17];
        return i>=20&&i<20+(int)tabs.size()?tabs[(size_t)i-20]:nullptr;
    }
    Rectangle<int> area(int i){return i<3?row(i).reduced(4):surface.getLocalArea(target(i),target(i)->getLocalBounds());}
    int chosenSlot() const{
        if(at>=0&&at<3) return first+at;
        if(at>=11&&at<17) return first+(at-11)/2;
        for(int i=0;i<3;++i) if(editKeys[i].isVisible()) return first+i;
        return first;
    }
    void place(int i){
        at=i;
        cursor.setBounds(area(i).expanded(5));
        cursor.adjusting=adjusting;
        cursor.setVisible(true);
        cursor.repaint();
    }
    void moveCursor(int dir){
        if(at<0){place(0);return;}
        // At the edge of the list, scroll to the next slot instead of leaving it.
        if(dir==down&&(at==2||at==16)&&first+3<shown){scrollTo(first+1);place(at==16?15:2);return;}
        if(dir==up&&(at==0||at==11)&&first>0){scrollTo(first-1);place(at==11?12:0);return;}
        auto from=area(at);
        int best=-1;
        float cost=1e9f;
        for(int i=0;i<20+(int)tabs.size();++i){
            if(i==at||!reachable(i)) continue;
            auto to=area(i);
            const auto d=to.getCentre()-from.getCentre();
            const bool vertical=dir<=down;
            const int ahead=dir==up?from.getY()-to.getBottom():dir==down?to.getY()-from.getBottom():dir==left?from.getX()-to.getRight():to.getX()-from.getRight();
            if(ahead<-12) continue;
            const int side=vertical?jmax(0,jmax(to.getX()-from.getRight(),from.getX()-to.getRight())):jmax(0,jmax(to.getY()-from.getBottom(),from.getY()-to.getBottom()));
            const float c=(float)jmax(0,ahead)+4.f*(float)side+.2f*(float)std::abs(vertical?d.x:d.y);
            if(c<cost){cost=c;best=i;}
        }
        if(best>=0) place(best);
    }
    void change(double amount,bool step){
        if(at>=3&&at<17){
            auto& d=dials[at-3];
            if(step&&(d.root||d.integer)) d.setValue(d.getValue()+(amount>0?1:-1),sendNotificationSync);
            else{
                // Collect small pushes until they are worth a whole step.
                carry+=amount*.02;
                const double p=jlimit(0.,1.,d.valueToProportionOfLength(d.getValue())+carry),before=d.getValue();
                d.setValue(d.proportionOfLengthToValue(p),sendNotificationSync);
                if(d.getValue()!=before||p<=0||p>=1) carry=0;
            }
        }else if(at>=17&&at<20&&step){
            auto& m=menus[at-17];
            const int n=m.getNumItems();
            m.setSelectedItemIndex((m.getSelectedItemIndex()+(amount>0?-1:1)+n)%n,sendNotificationSync);
        }
    }
    void pressed(int b){
        if(b==volUp||b==volDown){dials[7].setValue(dials[7].getValue()+(b==volUp?.05:-.05),sendNotificationSync);return;}
        if(b==start){proc.running=!proc.running.load();pads[start].lit=proc.running;pads[start].repaint();return;}
        if(b==select){auto& m=menus[1];m.setSelectedItemIndex((m.getSelectedItemIndex()+1)%m.getNumItems(),sendNotificationSync);return;}
        if(b==home){
            bool open=edit.slot>=0;
            for(Component* c:std::initializer_list<Component*>{&arp,&settings,&fxPage,&chaosPage,&themes,&presetPage,inputPage.get()}) open=open||(c!=nullptr&&c->isVisible());
            if(open) closePages(); else showSettings();
            return;
        }
        if(b==display){
            const float now=proc.brightness.load();
            proc.brightness=now>.9f?.8f:now>.7f?.6f:now>.5f?.4f:1.f;
            settings.sync();
            repaint();
            return;
        }
        if(b==note){proc.previewRequest=proc.previewPos.load()>=0?-2:edit.slot>=0?edit.slot:chosenSlot();return;}
        if(themes.isVisible()){
            if(b==up||b==down) themes.pick((current+(b==up?-1:1)+finishArt::count)%finishArt::count);
            else if(b==circle||b==cross) themes.setVisible(false);
            return;
        }
        if(settings.isVisible()){
            if(b==up||b==down) settings.move(b==up?-1:1);
            else if(b==left||b==right) settings.adjust(b==left?-1:1);
            else if(b==cross) settings.confirm();
            else if(b==circle) settings.setVisible(false);
            return;
        }
        if(presetPage.isVisible()){
            if(b<=right) presetPage.move(b==left?-1:b==right?1:0,b==up?-1:b==down?1:0);
            else if(b==cross) presetPage.confirm();
            else if(b==circle) closePages();
            return;
        }
        const bool onInput=inputPage!=nullptr&&inputPage->isVisible();
        if(onInput||fxPage.isVisible()||chaosPage.isVisible()||(edit.slot>=0&&edit.onSound())){
            auto& grid=onInput?inputPage->grid:fxPage.isVisible()?fxPage.grid:chaosPage.isVisible()?chaosPage.grid:edit.sound;
            if(b<=right) grid.move(b==left?-1:b==right?1:0,b==up?-1:b==down?1:0);
            else if(b==cross) grid.confirm();
            else if(b==triangle) grid.restore();
            else if(!grid.back()) closePages();
            return;
        }
        if(arp.isVisible()){
            if(b==up||b==down) arp.move(0,b==up?-1:1);
            else if(b==left||b==right) arp.move(b==left?-1:1,0);
            else if(b==cross) arp.toggle();
            else if(b==triangle) arp.restoreChosen();
            else arp.setVisible(false);
            return;
        }
        if(edit.slot>=0){
            if(b==up||b==down) edit.choose(b==up?-1:1);
            else if(b==left||b==right) edit.nudge(b==left?-1:1);
            else if(b==cross) edit.togglePlay();
            else if(b==triangle) edit.toggleReverse();
            else edit.shut();
            return;
        }
        if(b<=right){
            if(adjusting) change(b==up||b==right?1:-1,true);
            else moveCursor(b);
            return;
        }
        if(b==square){const int s=chosenSlot();if(editKeys[(size_t)(s-first)].isVisible()){closePages();edit.open(s);}return;}
        if(b==circle){adjusting=false;if(at>=0){cursor.setVisible(false);at=-1;}return;}
        if(at<0){place(0);return;}
        if(b==triangle){
            if(at>=3&&at<17) dials[at-3].setValue(dials[at-3].initial,sendNotificationSync);
            if(at>=17&&at<20) menus[at-17].setSelectedId(menus[at-17].initial,sendNotificationSync);
            return;
        }
        if(b==cross){
            if(at<3){if(editKeys[(size_t)at].isVisible()&&!ArpProcessor::liveSlot(first+at)){closePages();edit.open(first+at);} else browse(first+at);}
            else if(at>=20) static_cast<panel::Key*>(target(at))->triggerClick();
            else if(proc.lockMode){
                if(auto* l=dynamic_cast<panel::Lockable*>(target(at))) proc.toggleLock(l->lockId);
                target(at)->repaint();
            }else{adjusting=!adjusting;place(at);}
        }
    }
    double value(const char* id,int slot) const{return proc.params.getRawParameterValue(id+String(slot+1))->load();}
    static File& folder(){static File f;return f;}
    static File lastFolder(){return folder();}
    void take(int slot,const File& f){
        folder()=f.getParentDirectory();
        if(!proc.load(slot,f,true)){
            notice[slot]="Can't read "+f.getFileName();
            noticeUntil=Time::getMillisecondCounter()+3000;
        }else{
            proc.updateHostDisplay(AudioProcessorListener::ChangeDetails().withNonParameterStateChanged(true));
            if(edit.slot==slot) edit.open(slot);
        }
        syncSlots();
    }
    void syncSlots(){
        seen=proc.revision.load();
        for(int i=0;i<3;++i){
            std::vector<float> p;
            String n;
            if(i<shown) proc.getDisplay(first+i,p,n);
            editKeys[i].setVisible(!p.empty());
            muteKeys[i].setVisible(!p.empty());
        }
        edit.refresh();
        repaintSlots();
    }
    void repaintSlots(){repaint(getLocalArea(&surface,Rectangle<int>(520,156,760,292)));}
    void timerCallback() override{
        syncFinish();
        if(seen!=proc.revision.load()) syncSlots();
        edit.tick();
        pad.tick();
        meter.tick(proc);
        presets.tick();
        if(isEffect&&first==0) repaint(getLocalArea(&surface,row(0)));
        if(const float push=stick.push();std::abs(push)>.15f){
            if(inputPage!=nullptr&&inputPage->isVisible()) inputPage->grid.turn(push);
            else if(fxPage.isVisible()) fxPage.grid.turn(push);
            else if(chaosPage.isVisible()) chaosPage.grid.turn(push);
            else if(edit.slot>=0&&edit.onSound()) edit.sound.turn(push);
            else if(edit.slot>=0) edit.nudge(push>0?1:-1);
            else if(arp.isVisible()){if(++stickBeat%4==0) arp.nudge(push>0?1:-1);}
            else if(!settings.isVisible()&&!themes.isVisible()){
                if(at<3) place(10);  // nothing to turn yet, so start on GAIN
                change(push*.8,false);
            }
        }
        double sum=0;
        for(int i=first;i<jmin(first+3,maxSlots);++i) sum+=value("start",i)*(i+1)+value("end",i)*(i+5.3)+value("mute",i)*(i+40);
        if(shown!=proc.slotCount()) scrollTo(first);
        if(arp.isVisible()) arp.tick();
        if(sum!=trims){trims=sum;repaintSlots();}
        if(noticeUntil!=0&&Time::getMillisecondCounter()>noticeUntil){
            noticeUntil=0;
            for(auto& n:notice) n.clear();
            repaintSlots();
        }
    }
    Image photo;
    struct Look final : LookAndFeel_V4 {
        Look(){
            setColour(PopupMenu::backgroundColourId,Colour(0xff063a78));
            setColour(PopupMenu::textColourId,panel::white);
            setColour(PopupMenu::highlightedBackgroundColourId,Colour(0xff1793c8));
            setColour(PopupMenu::highlightedTextColourId,Colours::white);
            setColour(TooltipWindow::backgroundColourId,Colour(0xf0052e67));
            setColour(TooltipWindow::textColourId,panel::white);
            setColour(TooltipWindow::outlineColourId,panel::line);
        }
        Font getPopupMenuFont() override{return panel::font(19);}
    } look;
    SharedResourcePointer<panel::FontHolder> keepFont;
    Image backdrop;
    float backdropScale=0;
    Component surface;
    std::array<panel::Key,3> editKeys;
    panel::Key theme;
    panel::ThemeList themes;
    SampleEdit edit{proc};
    SettingsPage settings{proc};
    ArpPage arp{proc};
    KnobPage fxPage{proc,"FX",fxKnobs,{{"CLEAN",{20000,0,0,0,0,100,0,6,35,0,50,0}},{"SPACE",{9000,10,0,0,0,150,0,8,62,38,88,45}},
        {"LO-FI",{3800,25,0,35,52,70,20,4,30,12,30,12}},{"CLUB",{14000,20,0,30,0,120,75,6,40,18,45,14}},{"RADIO",{1700,55,2,60,30,40,0,1,20,8,20,5}}}};
    KnobPage chaosPage{proc,"CHAOS",chaosKnobs,{{"OFF",{0,35,25,30,35,15,15,25,12,50,30,10}},{"TAME",{45,20,15,25,35,0,5,0,0,40,20,5}},
        {"WILD",{75,45,40,45,55,25,20,40,20,75,45,12}},{"MELT",{100,70,55,60,80,60,70,75,45,100,70,20}}}};
    PresetBook presets{proc};
    TopBar topBar;
    PresetPage presetPage{presets};
    SideSwitch presetSwitch;
    ChaosPad pad{proc};
    Meter meter;
    std::array<panel::Key,3> muteKeys;
    std::array<std::unique_ptr<APVTS::ButtonAttachment>,3> muteLinks;
    panel::Key settingsKey,arpKey,fxKey,chaosKey,dice,lockKey,inputKey;
    std::vector<panel::Key*> tabs;
    std::unique_ptr<KnobPage> inputPage{isEffect?new KnobPage(proc,"INPUT",inputKnobs,{},8):nullptr};
    std::vector<std::pair<String,float>> before;
    int first=0,shown=0,stickBeat=0;
    bool onRail=false;
    uint32 lastWheel=0;
    Cursor cursor;
    Component console;
    std::array<Pad,padCount> pads;
    Stick stick;
    TooltipWindow tips{this,600};
    int at=-1;
    bool adjusting=false;
    double carry=0;
    Image shell;
    std::array<String,maxSlots> notice;
    uint32 noticeUntil=0;
    double trims=-1;
    int seen=-1;
    bool ready=false;
    int current=-1;
    int hover=-1;
    std::array<panel::Dial,14> dials;
    std::array<panel::Menu,3> menus;
    std::array<std::unique_ptr<APVTS::SliderAttachment>,14> sliders;
    std::array<std::unique_ptr<ParameterAttachment>,3> boxes;
    std::unique_ptr<FileChooser> chooser;
};
