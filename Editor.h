#pragma once
#include "Home.h"
#include "HostMenu.h"
#include "Crisp.h"
#include "Wheel.h"
namespace lcd {
// The two displays, measured on the 1600 x 1416 photo. Each is its own component, so
// nothing drawn or clicked can leave its bezel.
inline void parameterMenu(Component& at,AudioProcessorParameter* q,psp::ArpProcessor* arp,const String& lock){
    std::vector<hostmenu::Extra> extras;
    if(arp!=nullptr&&lock.isNotEmpty()) extras.push_back({arp->isLocked(lock)?"Unlock":"Lock",[arp,lock,safe=Component::SafePointer<Component>(&at)]{arp->toggleLock(lock);if(safe!=nullptr) safe->repaint();}});
    hostmenu::show(at,q,extras);
}
const Rectangle<int> upperArea(402,205,801,478),lowerArea(485,755,635,476);
struct Knob final:Slider{
    int tint=0;
    bool chosen=false;
    float titleSize=20,valueSize=23;
    String title;
    std::function<String(double)> words;
    std::function<void()> touched;
    psp::ArpProcessor* arp=nullptr;     // for locks
    AudioProcessorParameter* host=nullptr;   // what the DAW automates
    String lockId;
    Knob(){
        setSliderStyle(RotaryHorizontalVerticalDrag);
        setTextBoxStyle(NoTextBox,false,0,0);
        setMouseDragSensitivity(190);
        setMouseCursor(MouseCursor::UpDownResizeCursor);
    }
    bool swallow=false;
    bool shut() const{return arp!=nullptr&&arp->isLocked(lockId);}
    void mouseDown(const MouseEvent& e) override{
        // Right-click, or any click in lock mode, is about the lock.
        swallow=arp!=nullptr&&(e.mods.isPopupMenu()||arp->lockMode);
        if(swallow){if(e.mods.isPopupMenu()) parameterMenu(*this,host,arp,lockId); else{arp->toggleLock(lockId);repaint();}return;}
        if(touched) touched();
        Slider::mouseDown(e);
    }
    void mouseDrag(const MouseEvent& e) override{if(!swallow) Slider::mouseDrag(e);}
    void mouseUp(const MouseEvent& e) override{if(!swallow) Slider::mouseUp(e);swallow=false;}
    void mouseDoubleClick(const MouseEvent& e) override{if(arp==nullptr||(!arp->lockMode&&!e.mods.isPopupMenu())) Slider::mouseDoubleClick(e);}
    void paint(Graphics& g) override{
        auto r=getLocalBounds().toFloat().reduced(4,4).withTrimmedBottom(3);
        const auto accent=colour(tint);
        tile(g,r);
        const bool hot=isMouseOverOrDragging()||hasKeyboardFocus(false);
        if(hot||chosen) corners(g,r.reduced(1),hot?1.f:.55f);
        type(g,title,r.withHeight(titleSize*1.45f).translated(0,3),titleSize);
        // the dial fills whatever is left between the name and the value
        const float above=r.getY()+titleSize*1.5f+3,below=r.getBottom()-valueSize*1.45f;
        const float R=jmin((below-above)*.5f-4,r.getWidth()*.34f),thick=jmin(8.f,R*.21f);
        const juce::Point<float> c(r.getCentreX(),(above+below)*.5f+R*.08f);
        const float a=-2.35f,p=(float)valueToProportionOfLength(getValue()),angle=a+4.7f*p;
        const float zero=getMinimum()<0?a+4.7f*(float)valueToProportionOfLength(0):a;
        Path back;
        back.addCentredArc(c.x,c.y,R,R,0,a,-a,true);
        g.setColour(sh(0xffd3dae2));
        g.strokePath(back,PathStrokeType(thick,PathStrokeType::curved,PathStrokeType::rounded));
        if(std::abs(angle-zero)>.02f){
            Path on;
            on.addCentredArc(c.x,c.y,R,R,0,jmin(zero,angle),jmax(zero,angle),true);
            g.setColour(accent);
            g.strokePath(on,PathStrokeType(thick,PathStrokeType::curved,PathStrokeType::rounded));
        }
        const auto cap=Rectangle<float>(R*1.42f,R*1.42f).withCentre(c);
        g.setGradientFill(ColourGradient(Colour(0x40203248),c.x,c.y+4,Colour(0x00203248),c.x+R*.98f,c.y+4,true));
        g.fillEllipse(cap.expanded(R*.27f).translated(0,4));
        g.setGradientFill(ColourGradient(Colour(night?0xff566275:0xffffffff),c.x,cap.getY(),Colour(night?0xff343d4b:0xffdbe2ea),c.x,cap.getBottom(),false));
        g.fillEllipse(cap);
        g.setColour(Colour(night?0xff161b23:0xffbcc7d3));g.drawEllipse(cap,1.2f);
        g.setColour(accent.darker(.12f));
        g.fillEllipse(Rectangle<float>(9,9).withCentre(c.getPointOnCircumference(R*.46f,angle)));
        const auto v=words?words(getValue()):getTextFromValue(getValue());
        type(g,v,r.withTop(r.getBottom()-valueSize*1.5f),valueSize);
        if(arp!=nullptr&&(shut()||arp->lockMode)) badge(g,Rectangle<float>(18,18).withCentre({r.getRight()-13,r.getY()+13}),lock,shut()?colour(1):sh(0xffc3ccd6));
    }
};
struct Tile final:Button{
    int symbol=0,tint=0;
    float size=22;
    bool tab=false,small=false;
    std::function<void()> onRight;
    void mouseDown(const MouseEvent& e) override{if(e.mods.isPopupMenu()&&onRight){onRight();return;}Button::mouseDown(e);}
    Tile():Button({}){setMouseCursor(MouseCursor::PointingHandCursor);}
    bool plain=false;
    void paintButton(Graphics& g,bool over,bool down) override{
        auto r=getLocalBounds().toFloat().reduced(5,4).withTrimmedBottom(3);
        const bool on=getToggleState();
        tile(g,r,13,down);
        if(isEnabled()&&(over||(tab&&on)||hasKeyboardFocus(true))) corners(g,r.reduced(1),1.f);
        if(plain){
            type(g,getButtonText(),r,size,isEnabled()?(on?teal:ink):ink.withAlpha(.4f));
            if(on) corners(g,r.reduced(1),1.f);
            return;
        }
        const float s=small?25.f:jmin(34.f,r.getHeight()-12),gap=small?6.f:10.f;
        g.setFont(font(size));
        const float wide=font(size).getStringWidthFloat(getButtonText());
        const float x=r.getCentreX()-(s+gap+wide)*.5f;
        const bool dull=!isEnabled()||(getClickingTogglesState()&&!on);
        badge(g,Rectangle<float>(x,r.getCentreY()-s*.5f,s,s),symbol,dull?sh(0xffa9b5c2):colour(tint));
        type(g,getButtonText(),{x+s+gap,r.getY(),wide+8,r.getHeight()},size,isEnabled()?(on?teal:ink):ink.withAlpha(.45f),Justification::centredLeft);
    }
};
struct List final:ComboBox{
    int symbol=0,tint=0;
    psp::ArpProcessor* arp=nullptr;
    AudioProcessorParameter* host=nullptr;
    String lockId;
    bool swallow=false;
    void mouseDown(const MouseEvent& e) override{
        swallow=arp!=nullptr&&(e.mods.isPopupMenu()||arp->lockMode);
        if(swallow){if(e.mods.isPopupMenu()) parameterMenu(*this,host,arp,lockId); else{arp->toggleLock(lockId);repaint();}} else ComboBox::mouseDown(e);
    }
    void mouseUp(const MouseEvent& e) override{if(!swallow) ComboBox::mouseUp(e);swallow=false;}
    void mouseDrag(const MouseEvent& e) override{if(!swallow) ComboBox::mouseDrag(e);}
    void paint(Graphics& g) override{
        auto r=getLocalBounds().toFloat().reduced(5,4).withTrimmedBottom(3);
        tile(g,r,13);
        if(isMouseOverOrDragging()||hasKeyboardFocus(true)||isPopupActive()) corners(g,r.reduced(1),1.f);
        badge(g,Rectangle<float>(r.getX()+11,r.getCentreY()-16,32,32),symbol,colour(tint));
        type(g,getText(),r.withTrimmedLeft(53).withTrimmedRight(34),23,ink,Justification::centredLeft);
        const juce::Point<float> c(r.getRight()-22,r.getCentreY());
        Path p;
        p.startNewSubPath(c.x-7,c.y-3.5f);p.lineTo(c.x,c.y+3.5f);p.lineTo(c.x+7,c.y-3.5f);
        g.setColour(ink);g.strokePath(p,PathStrokeType(3,PathStrokeType::curved,PathStrokeType::rounded));
        if(arp!=nullptr&&(arp->isLocked(lockId)||arp->lockMode)) badge(g,Rectangle<float>(20,20).withCentre({r.getRight()-48,r.getCentreY()}),lock,arp->isLocked(lockId)?colour(1):sh(0xffc3ccd6));
    }
};
// Pale grid behind both displays, with a light glass edge over it.
struct Display:Component{
    const std::atomic<float>* brightness=nullptr;
    Display(){setInterceptsMouseClicks(false,true);}
    void paint(Graphics& g) override{
        const float w=(float)getWidth(),h=(float)getHeight();
        g.setGradientFill(ColourGradient(Colour(night?0xff1d232d:0xfffcfdff),0,0,Colour(night?0xff11151c:0xffcbd1db),w,h,false));
        g.fillAll();
        for(float y=-38;y<h;y+=92) for(float x=-26;x<w;x+=94){
            g.setColour(Colours::white.withAlpha(night?.025f:.34f));
            g.fillRoundedRectangle(x,y,84,82,14);
            g.setColour(Colour(0x168391a3));
            g.drawRoundedRectangle(x,y,84,82,14,1.6f);
        }
        content(g);
    }
    void paintOverChildren(Graphics& g) override{
        const float w=(float)getWidth();
        g.setGradientFill(ColourGradient(Colours::black.withAlpha(.20f),0,0,Colours::transparentBlack,0,9,false));
        g.fillRect(0.f,0.f,w,9.f);
        Path sheen;
        sheen.startNewSubPath(w*.62f,0);sheen.lineTo(w,0);sheen.lineTo(w,(float)getHeight()*.55f);sheen.closeSubPath();
        g.setColour(Colours::white.withAlpha(.06f));
        g.fillPath(sheen);
        if(brightness!=nullptr&&brightness->load()<1){g.setColour(Colours::black.withAlpha(1-brightness->load()));g.fillAll();}
    }
    virtual void content(Graphics&){}
};
struct Upper final:Display{
    DualFX& p;
    float shown[2]={-60,-60};
    explicit Upper(DualFX& proc):p(proc){brightness=&proc.engine->brightness;}
    static Rectangle<float> scope(){return {14,62,773,112};}
    void content(Graphics& g) override{
        badge(g,{16,14,36,36},wave,colour(0));
        type(g,"ArpShot Fx",{62,10,250,44},29,ink,Justification::centredLeft);
        tile(g,scope(),15);
        const float left=30,wide=502,cy=scope().getCentreY();
        g.setColour(sh(0xffe1e7ed));
        g.fillRect(left,cy-1,wide,2.f);
        const int head=p.cursor.load();
        Path trace;
        for(int i=0;i<128;++i){
            const float h=jlimit(1.2f,44.f,44*p.trace[(size_t)((head+i)%128)].load());
            trace.addRoundedRectangle(left+i*wide/128.f,cy-h,wide/128.f*.72f,2*h,1.2f);
        }
        g.setGradientFill(ColourGradient(colour(0).withAlpha(.35f),left,0,colour(0),left+wide,0,false));
        g.fillPath(trace);
        for(int ch=0;ch<2;++ch){
            const float y=82.f+ch*42;
            type(g,ch?"R":"L",{546,y,26,30},21);
            for(int i=0;i<16;++i){
                const auto col=i==15?colour(3):i>=13?colour(1):colour(2);
                g.setColour(shown[ch]>-48.f+3*i?col:sh(0xffd9e0e7));
                g.fillRoundedRectangle(576.f+i*8.2f,y+4,6.2f,22,2);
            }
            type(g,shown[ch]<-59?String("-inf"):String(shown[ch],1),{710,y,66,30},19,ink,Justification::centredRight);
        }
    }
    bool tick(){
        bool moved=false;
        for(int ch=0;ch<2;++ch){
            const float db=jmax(-60.f,Decibels::gainToDecibels(p.peaks[ch].load(),-60.f)),was=shown[ch];
            shown[ch]=db>was?db:jmax(db,was-1.6f);
            moved=moved||shown[ch]!=was;
        }
        const int now=p.cursor.load();
        moved=moved||now!=last;
        last=now;
        return moved;
    }
    int last=-1;
};
// The photo's own buttons.
struct Pad final:Button{
    Pad():Button({}){setMouseCursor(MouseCursor::PointingHandCursor);setWantsKeyboardFocus(false);setMouseClickGrabsKeyboardFocus(false);}
    float corner=999;
    void paintButton(Graphics& g,bool over,bool down) override{
        if(!over&&!down) return;
        auto r=getLocalBounds().toFloat().reduced(3);
        const float c=jmin(corner,jmin(r.getHeight(),r.getWidth())*.5f);
        g.setColour(down?Colours::black.withAlpha(.28f):Colours::white.withAlpha(.16f));
        g.fillRoundedRectangle(r,c);
    }
};
// The circle pad. It leans the way it is pushed and springs back when let go.
struct Stick final:Component,SettableTooltipClient{
    const crisp::Fitted* shell=nullptr;
    juce::Point<float> lean;
    static constexpr float radius=75,reach=22;
    Stick(){setMouseCursor(MouseCursor::DraggingHandCursor);}
    void paint(Graphics& g) override{
        const auto c=getLocalBounds().toFloat().getCentre();
        const auto ring=Rectangle<float>(radius*2,radius*2).withCentre(c);
        if(lean!=juce::Point<float>()&&shell!=nullptr){
            g.setGradientFill(ColourGradient(Colour(0xff10151d),c.x,c.y,Colour(0xff272f3b),c.x+radius,c.y,true));
            g.fillEllipse(ring.expanded(1));
            Path clip;clip.addEllipse(ring+lean);
            g.setColour(Colour(0x50000000));g.fillEllipse((ring+lean).translated(0,7));
            Graphics::ScopedSaveState save(g);
            g.reduceClipRegion(clip);
            g.setOpacity(1.f);
            crisp::draw(g,*shell,lean-getPosition().toFloat());
        }
        if(isMouseOverOrDragging()){g.setColour(Colours::white.withAlpha(.35f));g.drawEllipse((ring+lean).reduced(2),3);}
    }
    bool hitTest(int x,int y) override{return getLocalBounds().getCentre().getDistanceFrom({x,y})<(int)radius+8;}
    void mouseEnter(const MouseEvent&) override{repaint();}
    void mouseExit(const MouseEvent&) override{repaint();}
    void mouseDrag(const MouseEvent& e) override{
        auto d=e.getOffsetFromDragStart().toFloat()*.6f;
        const float far=d.getDistanceFromOrigin();
        lean=far>reach?d*(reach/far):d;
        repaint();
    }
    void mouseUp(const MouseEvent&) override{lean={};repaint();}
    float push() const{return jlimit(-1.f,1.f,(std::abs(lean.x)>std::abs(lean.y)?lean.x:-lean.y)/reach);}
};
struct HomeLook:LookAndFeel_V4{
    HomeLook(){setColour(ComboBox::textColourId,Colours::transparentBlack);tune();}
    void tune(){
        setColour(PopupMenu::backgroundColourId,Colour(night?0xff1f2631:0xfff8fafc));
        setColour(PopupMenu::textColourId,ink);
        setColour(PopupMenu::highlightedBackgroundColourId,Colour(night?0xff2a5b52:0xffc9f4e8));
        setColour(PopupMenu::highlightedTextColourId,ink);
        setColour(TooltipWindow::backgroundColourId,Colour(night?0xff1f2631:0xfff8fafc));
        setColour(TooltipWindow::textColourId,ink);
        setColour(TooltipWindow::outlineColourId,Colour(night?0xff465264:0xffb7c2cf));
    }
    Font getPopupMenuFont() override{return font(15);}
};
// How each arp setting reads on a dial.
inline String say(const String& full,double x,double seconds){
    const String id=full.trimCharactersAtEnd("0123456789");
    const int n=roundToInt(x);
    if(id=="insrc") return StringArray{"Live","Catch","Freeze"}[n];
    if(id=="inchord") return StringArray{"MIDI only","Single","Octaves","Fifths","Major","Minor","Sus","Minor 7","Major 9","Cluster"}[n];
    if(id=="fxtype") return StringArray{"Low","High","Band"}[n];
    if(id=="dtime") return psp::echoNames[n];
    if(id=="key") return psp::keyNames[n];
    if(id=="scale") return psp::scaleNames[n];
    if(id=="root") return MidiMessage::getMidiNoteName(n,true,true,5);
    if(id=="start"||id=="end") return String(x*seconds,3)+" s";
    if(id=="pan") return n==0?String("Centre"):n<0?"L "+String(-n):"R "+String(n);
    if(id=="fxcut"||id=="highcut"||id=="lowcut") return x>=19900?String("Open"):id=="lowcut"&&x<=20.5?String("Off"):x>=1000?String(x*.001,1)+" kHz":String(n)+" Hz";
    if(id=="ingain"||id=="inthresh") return String(n)+" dB";
    if(id=="fine"||id=="spread") return String(n)+" ct";
    if(id=="transpose") return (n>0?"+":"")+String(n);
    if(id=="steps"||id=="octaves"||id=="slots") return String(n);
    if(StringArray{"attack","release","glide","fadein","fadeout","late","satt","inhold","inlen","inspray"}.contains(id)) return x>=1000?String(x*.001,2)+" s":String(n)+" ms";
    if(StringArray{"gate","swing","slide","gain","vol"}.contains(id)) return String(x,2);
    return String(n)+"%";
}
// The waveform of the chosen oneshot. Drag S and E, wheel to zoom. Slot 1 shows the track itself.
class Wave final:public Component{
public:
    explicit Wave(psp::ArpProcessor& a):arp(a){}
    int slot=0;
    std::function<void(int,double)> moved;     // 0 start, 1 end
    std::function<void()> browse;
    void reset(){viewA=0;viewB=1;seen=-1;}
    void tick(){
        const float now=arp.previewPos.load();
        const double sum=value("start")+value("end")*3+value("fadein")*7+value("fadeout")*11+(value("reverse")>.5?90:0)+slot*1000+arp.revision.load()*13.7;
        if(live()||now!=head||sum!=seen){head=now;seen=sum;repaint();}
    }
    void paint(Graphics& g) override{
        auto r=getLocalBounds().toFloat().reduced(4,3);
        tile(g,r,12);
        auto w=area().toFloat();
        std::vector<float> cols;String name;
        if(live()) arp.getDisplay(0,cols,name);
        else{arp.getDisplay(slot,cols,name);if(!cols.empty()){cols.resize((size_t)area().getWidth());arp.getColumns(slot,viewA,viewB,cols);}}
        if(cols.empty()){
            type(g,name.isNotEmpty()?"Missing: "+name:"Drop a oneshot here, or click",w,22,name.isNotEmpty()?colour(3):ink);
            return;
        }
        Graphics::ScopedSaveState save(g);
        g.reduceClipRegion(area());
        const double a=jmin(value("start"),value("end")),b=jmax(value("start"),value("end"));
        const float cy=w.getCentreY(),step=w.getWidth()/(float)cols.size();
        for(size_t i=0;i<cols.size();++i){
            const double at=viewA+(viewB-viewA)*(double)i/(double)cols.size();
            const float h=jmin(1.f,cols[i])*(w.getHeight()*.5f-3)+.8f;
            g.setColour(live()||(at>=a&&at<=b)?colour(live()?2:0):sh(0xffc9d3dc));
            g.fillRect(w.getX()+step*(float)i,cy-h,step+.1f,h*2);
        }
        type(g,name,w.withHeight(24).reduced(6,0),17,ink,Justification::centredLeft);
        if(live()) return;
        const double len=jmax(.001,arp.seconds(slot)),fi=value("fadein")*.001/len,fo=value("fadeout")*.001/len;
        const bool rev=value("reverse")>.5;
        const double l=jmin(b-a,rev?fo:fi),q=jmin(b-a,rev?fi:fo);
        g.setColour(ink.withAlpha(.55f));
        if(l>0) g.drawLine(toX(a),w.getBottom(),toX(a+l),w.getY(),2);
        if(q>0) g.drawLine(toX(b-q),w.getY(),toX(b),w.getBottom(),2);
        for(int k=0;k<2;++k){
            const float x=toX(k?b:a);
            g.setColour(mint);g.fillRect(x-1.5f,w.getY(),3.f,w.getHeight());
            Rectangle<float> flag(k?x-21:x,w.getBottom()-24,21,24);
            g.fillRoundedRectangle(flag,4);
            g.setFont(font(16));g.setColour(Colours::white);g.drawText(k?"E":"S",flag,Justification::centred,false);
        }
        if(head>=0){g.setColour(colour(3));g.fillRect(toX(head)-1,w.getY(),2.5f,w.getHeight());}
    }
    void mouseDown(const MouseEvent& e) override{
        grab=-1;
        std::vector<float> c;String n;arp.getDisplay(slot,c,n);
        if(live()) return;
        if(c.empty()){if(browse) browse();return;}
        const double a=jmin(value("start"),value("end")),b=jmax(value("start"),value("end"));
        grab=std::abs(e.x-toX(a))<=std::abs(e.x-toX(b))?0:1;
        arp.params.getParameter((grab?"end":"start")+String(slot+1))->beginChangeGesture();
        mouseDrag(e);
    }
    void mouseDrag(const MouseEvent& e) override{
        if(grab<0) return;
        double at=jlimit(0.,1.,viewA+(viewB-viewA)*(e.x-area().getX())/(double)area().getWidth());
        const double gap=jmin(.5,.003/jmax(.003,arp.seconds(slot)));
        at=grab==0?jmin(at,value("end")-gap):jmax(at,value("start")+gap);
        auto* p=arp.params.getParameter((grab?"end":"start")+String(slot+1));
        p->setValueNotifyingHost((float)jlimit(0.,1.,at));
    }
    void mouseUp(const MouseEvent&) override{if(grab>=0) arp.params.getParameter((grab?"end":"start")+String(slot+1))->endChangeGesture();grab=-1;}
    void mouseWheelMove(const MouseEvent& e,const MouseWheelDetails& d) override{
        if(live()) return;
        double span=viewB-viewA;
        if(std::abs(d.deltaX)>std::abs(d.deltaY)||e.mods.isShiftDown()) viewA-=(d.deltaX+d.deltaY)*span*.5;
        else{
            const double f=(e.x-area().getX())/(double)area().getWidth(),at=viewA+span*f;
            span=jlimit(jmin(1.,.002/jmax(.002,arp.seconds(slot))),1.,span*std::pow(2.,-d.deltaY*2.));
            viewA=at-span*f;
        }
        viewA=jlimit(0.,1.-span,viewA);viewB=viewA+span;repaint();
    }
private:
    bool live() const{return slot==0;}
    double value(const char* id) const{return arp.params.getRawParameterValue(id+String(slot+1))->load();}
    Rectangle<int> area() const{return getLocalBounds().reduced(12,11);}
    float toX(double at) const{return (float)(area().getX()+(at-viewA)/(viewB-viewA)*area().getWidth());}
    psp::ArpProcessor& arp;
    double viewA=0,viewB=1,seen=-1;
    float head=-1;
    int grab=-1;
};
// Sixteen steps: on or off, velocity, transpose and repeats. Row names lock their row.
class Steps final:public Component{
public:
    explicit Steps(psp::ArpProcessor& a):arp(a){}
    std::function<AudioProcessorParameter*(const String&)> hostSide;
    void tick(){
        double sum=arp.uiStep.load()*1000+raw("steps")*11+(double)arp.lockCount()*7+(arp.lockMode?3:0);
        for(int i=0;i<16;++i) for(int k=0;k<4;++k) sum+=value(k,i)*(k*17+i+1.37);
        if(sum!=seen){seen=sum;repaint();}
    }
    void paint(Graphics& g) override{
        tile(g,getLocalBounds().toFloat().reduced(4,3),12);
        const char* names[]={"Step","Vel","Note","Hits"};
        const int count=(int)raw("steps"),now=arp.uiStep.load();
        for(int k=0;k<4;++k){
            const bool shut=arp.isLocked(id(k,0));
            type(g,names[k],{7,(float)cell(k,0).getY(),44,(float)cell(k,0).getHeight()},16,shut?Colour(night?0xfff5b547:0xffc27f08):ink);
            if(k==1&&(shut||arp.lockMode)) badge(g,{20,(float)cell(1,0).getBottom()-19,17,17},lock,shut?colour(1):sh(0xffc3ccd6));
        }
        for(int i=0;i<16;++i){
            const bool on=value(0,i)>.5f,in=i<count;
            const float fade=!in?.25f:on?1.f:.45f;
            if(i==now){g.setColour(mint.withAlpha(.30f));g.fillRoundedRectangle((float)cell(0,i).getX()-1,6,35,(float)getHeight()-13,5);}
            for(int k=0;k<4;++k){
                auto c=cell(k,i).toFloat().reduced(1.5f);
                const float v=value(k,i);
                const bool changed=k==0?on:k==2?v!=0:k==3?v>1.5f:false;
                g.setColour(k==1?sh(0xffdde4eb):changed?colour(k==0?0:k==2?1:3).withMultipliedAlpha(in?1.f:.3f):sh(0xffeef2f5));
                g.fillRoundedRectangle(c,4);
                if(k==1){g.setColour(colour(2).withAlpha(fade));g.fillRoundedRectangle(c.withTop(c.getBottom()-jmax(2.f,c.getHeight()*v*.01f)),4);continue;}
                g.setColour(sh(0xffbfcad5));g.drawRoundedRectangle(c,4,1);
                g.setFont(font(16));g.setColour((changed&&in?Colours::white:ink).withAlpha(in?1.f:.35f));
                g.drawText(k==0?String(i+1):k==2&&v>0?"+"+String((int)v):String((int)v),c,Justification::centred,false);
            }
        }
    }
    void mouseDown(const MouseEvent& e) override{
        held=-1;
        for(int k=0;k<4;++k) if(e.x<left&&e.y>=cell(k,0).getY()&&e.y<cell(k,0).getBottom()){arp.toggleLock(id(k,0));repaint();return;}
        for(int k=0;k<4;++k) for(int i=0;i<16;++i) if(cell(k,i).contains(e.getPosition())){held=k;column=i;}
        if(held<0) return;
        from=value(held,column);
        if(e.mods.isPopupMenu()){const auto which=id(held,column);if(hostSide) parameterMenu(*this,hostSide(which),&arp,id(held,0));held=-1;return;}
        if(held==0){brush=from>.5f?0.f:1.f;put(0,column,brush);}
        if(held==1) mouseDrag(e);
        if(held==3) put(3,column,from>3.5f?1.f:from+1);
    }
    void mouseDrag(const MouseEvent& e) override{
        if(held<0||held==3) return;
        const int i=jlimit(0,15,(e.x-left)/pitch);
        if(held==0) put(0,i,brush);
        if(held==1){auto c=cell(1,i);put(1,i,jlimit(0.f,100.f,std::round((float)(c.getBottom()-e.y)*100.f/(float)c.getHeight())));}
        if(held==2) put(2,column,jlimit(-24.f,24.f,from+std::round((float)-e.getDistanceFromDragStartY()/7.f)));
    }
    void mouseWheelMove(const MouseEvent& e,const MouseWheelDetails& d) override{
        const float lo[]={0,0,-24,1},hi[]={1,100,24,4};
        for(int k=0;k<4;++k) for(int i=0;i<16;++i) if(cell(k,i).contains(e.getPosition())&&d.deltaY!=0) put(k,i,jlimit(lo[k],hi[k],value(k,i)+(d.deltaY>0?1.f:-1.f)*(k==1?5.f:1.f)));
    }
    void shuffle(){
        auto& r=Random::getSystemRandom();
        const int notes[]={0,0,0,0,0,12,12,-12,7,5};
        const bool shut[]={arp.isLocked("son1"),arp.isLocked("svel1"),arp.isLocked("snote1"),arp.isLocked("shits1")};
        for(int i=0;i<16;++i){
            const float v[]={r.nextFloat()<.82f?1.f:0.f,(float)(55+r.nextInt(46)),(float)notes[r.nextInt(10)],r.nextFloat()<.14f?(float)(2+r.nextInt(2)):1.f};
            for(int k=0;k<4;++k) if(!shut[k]) put(k,i,v[k]);
        }
    }
    void clear(){for(int k=0;k<4;++k) if(!arp.isLocked(id(k,0))) for(int i=0;i<16;++i) restore(k,i);}
private:
    static constexpr int left=52,pitch=36;
    static Rectangle<int> cell(int k,int i){const int y[]={9,41,111,141},h[]={30,68,28,28};return {left+i*pitch,y[k],pitch-2,h[k]};}
    static String id(int k,int i){const char* n[]={"son","svel","snote","shits"};return n[k]+String(i+1);}
    float raw(const String& s) const{return arp.params.getRawParameterValue(s)->load();}
    float value(int k,int i) const{return raw(id(k,i));}
    void put(int k,int i,float v){
        auto* p=arp.params.getParameter(id(k,i));
        const float n=p->convertTo0to1(v);
        if(n==p->getValue()) return;
        p->beginChangeGesture();p->setValueNotifyingHost(n);p->endChangeGesture();repaint();
    }
    void restore(int k,int i){auto* p=arp.params.getParameter(id(k,i));put(k,i,p->convertFrom0to1(p->getDefaultValue()));}
    psp::ArpProcessor& arp;
    double seen=-1e9;
    int held=-1,column=0;
    float from=0,brush=1;
};
// Every saved preset, two across. Click one to load it.
class PresetList final:public Component{
public:
    explicit PresetList(psp::PresetBook& b):book(b){}
    void sync(){names=book.list();top=jlimit(0,jmax(0,(names.size()+1)/2-rows),top);repaint();}
    void show(){const int row=jmax(0,names.indexOf(book.proc.presetName))/2;top=jlimit(jmax(0,row-rows+1),row,top);repaint();}
    void paint(Graphics& g) override{
        for(int i=top*2;i<jmin(names.size(),(top+rows)*2);++i){
            auto c=cell(i).toFloat();
            const bool on=names[i]==book.proc.presetName;
            tile(g,c.reduced(4,3).withTrimmedBottom(2),10,on);
            if(on||i==over) corners(g,c.reduced(5,4).withTrimmedBottom(2),on?1.f:.5f);
            type(g,names[i],c.reduced(18,2),20,names[i]==psp::PresetBook::scratch?Colour(night?0xfff5b547:0xffc27f08):on?teal:ink,Justification::centredLeft);
        }
        const int all=(names.size()+1)/2;
        if(all>rows){
            Rectangle<float> rail((float)getWidth()-8,4,6,(float)getHeight()-8);
            g.setColour(sh(0xffd3dae2));g.fillRoundedRectangle(rail,3);
            g.setColour(colour(0));g.fillRoundedRectangle(rail.withTop(rail.getY()+rail.getHeight()*(float)top/(float)all).withHeight(rail.getHeight()*(float)rows/(float)all),3);
        }
    }
    void mouseMove(const MouseEvent& e) override{const int n=find(e.getPosition());if(n!=over){over=n;repaint();}}
    void mouseExit(const MouseEvent&) override{over=-1;repaint();}
    void mouseDown(const MouseEvent& e) override{const int n=find(e.getPosition());if(n>=0) book.go(names[n]);}
    void mouseWheelMove(const MouseEvent&,const MouseWheelDetails& d) override{if(d.deltaY!=0){top=jlimit(0,jmax(0,(names.size()+1)/2-rows),top+(d.deltaY>0?-1:1));repaint();}}
private:
    static constexpr int rows=5;
    Rectangle<int> cell(int i) const{const int w=(getWidth()-12)/2;return {(i%2)*w,(i/2-top)*47,w,47};}
    int find(juce::Point<int> p) const{for(int i=top*2;i<jmin(names.size(),(top+rows)*2);++i) if(cell(i).contains(p)) return i;return -1;}
    psp::PresetBook& book;
    StringArray names;
    int top=0,over=-1;
};
struct Heading final:Component{
    String words;float size=21;int align=Justification::centred;
    Heading(){setInterceptsMouseClicks(false,false);}
    void say(const String& s){if(s!=words){words=s;repaint();}}
    void paint(Graphics& g) override{type(g,words,getLocalBounds().toFloat(),size,ink,align);}
};
// Shell colours on the Setup page.
struct Swatches final:Component{
    std::function<void(int)> pick;int current=0;
    Colour own;
    static constexpr int count=7;     // the last is a colour of the user's own
    void paint(Graphics& g) override{
        static const unsigned c[]={0xff1f7be8,0xffe86e93,0xff2fc474,0xff8a4be0,0xff5b5d62,0xffe0442c};
        for(int i=0;i<count;++i){
            auto d=Rectangle<float>(32,32).withCentre({24.f+i*44,getHeight()*.5f});
            const Colour k=i<6?Colour(c[i]):own;
            if(i==6&&current!=6) wheel::rainbow(g,d);
            else{g.setGradientFill(ColourGradient(k.brighter(.3f),0,d.getY(),k.darker(.15f),0,d.getBottom(),false));g.fillEllipse(d);}
            g.setColour(i==current?mint:Colour(night?0xff465264:0xffb7c2cf));g.drawEllipse(i==current?d.expanded(4):d,i==current?4.f:1.2f);
        }
    }
    void mouseDown(const MouseEvent& e) override{const int i=jlimit(0,count-1,(e.x-2)/44);if(pick) pick(i);}
};
}
class DualEditor final:public AudioProcessorEditor,public FileDragAndDropTarget,private Timer{
public:
    enum Page{pMaster,pFx,pInput,pChaos,pTone,pSamples,pSound,pSteps,pPresets,pSetup,pages,pColour=pages};   // Colour opens from Setup and has no tab
    explicit DualEditor(DualFX& proc):AudioProcessorEditor(proc),p(proc),arp(*proc.engine),top(proc),
        original(ImageCache::getFromMemory(BinaryData::Console_png,BinaryData::Console_pngSize).convertedToFormat(Image::ARGB)){
        setLookAndFeel(&look);
        addAndMakeVisible(console);
        console.setInterceptsMouseClicks(false,true);
        buildPads();
        console.addAndMakeVisible(stick);
        stick.setBounds(Rectangle<int>(200,200).withCentre({214,519}));
        stick.shell=&fitted;
        stick.setTooltip("Push to turn the dial you used last. Setup can switch it to filter and chaos.");
        console.addAndMakeVisible(top);
        console.addAndMakeVisible(bottom);
        top.setBounds(lcd::upperArea);
        bottom.setBounds(lcd::lowerArea);
        bottom.brightness=&arp.brightness;
        buildTop();
        buildPages();
        choose(upper[7]);
        presets.loaded=[this]{pickSlot(slot);};
        presets.refresh=[this]{syncPresets();};
        pickSlot(0);
        syncPresets();
        dress();
        timerCallback();
        setResizable(true,true);setResizeLimits(660,582,1600,1411);
        if(auto* c=getConstrainer()) c->setFixedAspectRatio(1500./1323.);
        const int w=p.width.load();
        setSize(w,roundToInt(w*1323./1500.));
        ready=true;
        top.addChildComponent(boot);boot.setBounds(top.getLocalBounds());
        bottom.addChildComponent(cover);cover.setBounds(bottom.getLocalBounds());cover.setOpaque(true);
        cover.setMouseCursor(MouseCursor::PointingHandCursor);
        cover.tap=[this]{boot.stop();};
        boot.onStart=[this]{p.introSound.begin();};
        boot.onFrame=[this]{if(cover.fill!=boot.edge){cover.fill=boot.edge;cover.repaint();}};
        boot.onEnd=[this]{p.introSound.stop();cover.setVisible(false);};
        if(intro::due("ArpShotFx",p.introShown)){
            boot.begin();
            if(boot.isVisible()){cover.setVisible(true);cover.toFront(false);}
        }
        startTimerHz(30);
    }
    ~DualEditor() override{stopTimer();p.introSound.stop();arp.running=false;arp.previewRequest=-2;setLookAndFeel(nullptr);}
    void resized() override{
        console.setBounds(0,0,1600,1416);
        console.setTransform(AffineTransform::translation(-52.f,-44.f).scaled(getWidth()/1500.f,getHeight()/1323.f));
        backdrop=Image();
        if(ready) p.width=getWidth();
    }
    void paint(Graphics& g) override{
        lcd::setNight(shownDark);   // another open copy may be set differently
        const float scale=jlimit(1.f,3.f,g.getInternalContext().getPhysicalPixelScaleFactor());
        if(backdrop.isNull()||backdropScale!=scale){
            backdropScale=scale;
            backdrop=Image(Image::RGB,roundToInt(getWidth()*scale),roundToInt(getHeight()*scale),true);
            Graphics b(backdrop);
            b.addTransform(AffineTransform::scale(scale));
            paintConsole(b);
        }
        g.setOpacity(1.f);
        g.drawImage(backdrop,getLocalBounds().toFloat());
    }
    bool isInterestedInFileDrag(const StringArray& files) override{
        for(auto& f:files) if(File(f).hasFileExtension("wav;aif;aiff;mp3;flac;ogg")) return true;
        return false;
    }
    // Anywhere on the console will do. Files go to the chosen slot and the ones after it.
    void filesDropped(const StringArray& files,int,int) override{
        int to=jmax(1,slot);
        if(slot==0) while(to<psp::maxSlots-1&&to<arp.slotCount()&&filled(to)) ++to;
        const int first=to;
        for(auto& f:files){
            if(to>=psp::maxSlots) break;
            if(to>=arp.slotCount()) put("slots",(float)(to+1));
            take(to++,File(f));
        }
        pickSlot(first);
        change(pSamples);
    }
private:
    void paintConsole(Graphics& g){
        g.fillAll(Colour(0xff090e19));
        g.addTransform(AffineTransform::translation(-52.f,-44.f).scaled(getWidth()/1500.f,getHeight()/1323.f));
        g.setGradientFill(ColourGradient(Colour(0xff222b3b),800,600,Colour(0xff090e19),800,1500,true));
        g.fillRect(0,0,1600,1416);
        for(int i=0;i<8;++i){
            g.setColour(Colour(0x18000000));
            g.fillEllipse(Rectangle<float>(1500.f-i*70,76.f-i*8).withCentre({800.f,1368.f}));
        }
        g.setImageResamplingQuality(Graphics::highResamplingQuality);
        g.setOpacity(1.f);
        fitted=crisp::fit(shell,{0,0,1600,1416},AffineTransform::translation(-52.f,-44.f).scaled(getWidth()/1500.f,getHeight()/1323.f).scaled(backdropScale));
        crisp::draw(g,fitted);
        // the letters on the buttons, which were too small to survive in the photo
        const auto print=current==6&&wheel::light(Colour(painted))>.72f?Colour(painted).withMultipliedBrightness(.28f):current==4?Colour(0xffaab4c0):Colours::white.withAlpha(.86f);
        struct Mark{const char* s;float x,y,size;};
        for(auto& m:{Mark{"X",1392,440,32},Mark{"Y",1312,520,32},Mark{"A",1471,520,32},Mark{"B",1392,600,32},
                     Mark{"START",1400,823,20},Mark{"SELECT",1404,926,20},Mark{"POWER",1402,1168,17}}){
            g.setFont(lcd::font(m.size));
            g.setColour(print);
            g.drawText(m.s,Rectangle<float>(120,44).withCentre({m.x,m.y}),Justification::centred,false);
        }
        g.setColour(Colour(0xff06080d));
        for(auto r:{lcd::upperArea,lcd::lowerArea}) g.fillRect(r.expanded(4));
    }
    using Tile=lcd::Tile;
    using Knob=lcd::Knob;
    // ---- arp settings
    RangedAudioParameter* param(const String& id) const{return arp.params.getParameter(id);}
    static String slotId(const String& id,int i){return id=="root"?psp::rootId(i):id+String(i+1);}
    float value(const String& id) const{return arp.params.getRawParameterValue(id)->load();}
    void put(const String& id,float v){auto* q=param(id);q->beginChangeGesture();q->setValueNotifyingHost(q->convertTo0to1(v));q->endChangeGesture();}
    void flip(const String& id){put(id,value(id)>.5f?0.f:1.f);}
    // Ties a dial to an arp setting. Called again when another slot is chosen.
    void link(Knob& k,const String& id,const String& name,int tint){
        auto* q=param(id);
        jassert(q!=nullptr);
        k.onValueChange=nullptr;
        k.tint=tint&3;k.title=name;k.setName(name);k.setTitle(name);
        k.arp=&arp;k.lockId=id;k.host=p.hostSide(id);
        k.setRange(0.,1.,0.);
        k.setDoubleClickReturnValue(true,q->getDefaultValue());
        k.setValue(q->getValue(),dontSendNotification);
        k.words=[this,q,id](double v){return lcd::say(id,q->convertFrom0to1((float)v),arp.seconds(slot));};
        k.onDragStart=[q]{q->beginChangeGesture();};
        k.onDragEnd=[q]{q->endChangeGesture();};
        k.onValueChange=[q,&k]{
            const bool single=!k.isMouseButtonDown();
            if(single) q->beginChangeGesture();
            q->setValueNotifyingHost((float)k.getValue());
            if(single) q->endChangeGesture();
        };
        k.touched=[this,&k]{choose(k);};
        k.repaint();
    }
    void choose(Knob& k){
        if(picked==&k) return;
        if(picked!=nullptr){picked->chosen=false;picked->repaint();}
        picked=&k;k.chosen=true;k.repaint();
    }
    void key(Component& parent,Tile& b,const String& name,Rectangle<int> r,int symbol,int tint,const String& tip,std::function<void()> click){
        b.setButtonText(name);b.setName(name);b.setTitle(name);b.setTooltip(tip);
        b.symbol=symbol;b.tint=tint;b.onClick=std::move(click);
        b.setBounds(r);
        parent.addAndMakeVisible(b);
    }
    // A button on one of the pages.
    Tile& add(int page,const String& name,Rectangle<int> r,int symbol,int tint,const String& tip,std::function<void()> click){
        auto t=std::make_unique<Tile>();
        t->small=true;t->size=18;t->plain=symbol<0;
        key(bottom,*t,name,r,jmax(0,symbol),tint,tip,std::move(click));
        onPage(page,*t);
        buttons.push_back(std::move(t));
        return *buttons.back();
    }
    void onPage(int page,Component& c){bottom.addChildComponent(c);c.setVisible(false);members.push_back({&c,page});}
    Knob& dial(int page,const String& id,const String& name,int tint,Rectangle<int> r,float size=18){
        dials.push_back(std::make_unique<Knob>());
        auto& k=*dials.back();
        k.titleSize=k.valueSize=size;
        k.setBounds(r);
        link(k,id,name,tint);
        onPage(page,k);
        return k;
    }
    static constexpr int contentTop=94;
    void buildTop(){
        key(top,random,"RANDOM ARP",{244,6,184,54},lcd::die,3,"Rolls the arp only: rate, pattern, mode, the eight dials and the steps. Right-click to go back.",[this]{undoArp=psp::rollEverything(arp,1);});
        random.size=19;random.small=true;
        random.onRight=[this]{putBack(undoArp);};
        key(top,power,"ARP ON",{428,6,150,54},lcd::power,2,"Turns the arp effect on or off",{});
        power.small=true;power.size=20;
        power.setClickingTogglesState(true);
        coreAttach=std::make_unique<State::ButtonAttachment>(p.controls,"core",power);
        key(top,presetKey,"INIT",{578,6,218,54},lcd::folder,0,"Opens your presets. Right-click for the next one.",[this]{change(pPresets);});
        presetKey.small=true;presetKey.size=20;
        presetKey.onRight=[this]{presets.step(1);};
        const char* listIds[]={"rate","pattern","mode"};
        const int symbols[]={lcd::note,lcd::steps,lcd::layers};
        using namespace psp;
        static const std::vector<int> order[]={{6,7,8,9,0,11,10,1,2,3,4,5,12},
            {pOff,-1,pGlitch,pDrunk,pSpiral,pFractal,pBounce,pCascade,pStrum,pWaterfall,pRiser,psp::pSwarm,-1,pUp,pDown,pUpDown,pAltUp,pAltDown,pPop,pPop2,pConverge,pPlayed,-1,pRandom,pCrazy,-1,pChordgate,pStack,pRoot},{0,1,2}};
        for(int i=0;i<3;++i){
            auto& b=lists[(size_t)i];
            const String id(listIds[i]);
            auto* q=param(id);
            top.addAndMakeVisible(b);
            b.symbol=symbols[i];b.tint=i;
            b.arp=&arp;b.lockId=id;b.host=p.hostSide(id);
            b.setName(q->getName(32));b.setTitle(q->getName(32));b.setTooltip(q->getName(32));
            b.setBounds(9+262*i,180,260,62);
            const auto names=q->getAllValueStrings();
            for(int k:order[i]) if(k<0) b.addSeparator(); else b.addItem(names[k],k+1);
            b.onChange=[this,&b,id]{put(id,(float)(b.getSelectedId()-1));};
        }
        const char* ids[]={"octaves","gate","swing","attack","release","glide","slide","gain"};
        const char* names[]={"Octaves","Gate","Swing","Attack","Release","Glide","Slide","Gain"};
        for(int i=0;i<8;++i){
            auto& k=upper[(size_t)i];
            link(k,ids[i],names[i],i);
            k.titleSize=18;k.valueSize=20;
            top.addAndMakeVisible(k);
            k.setBounds(8+98*i,246,99,224);
        }
    }
    void buildPages(){
        using namespace lcd;
        const char* names[]={"Master","FX","Input","Chaos","Tone","Samples","Sound","Steps","Presets","Setup"};
        const char* tips[]={"EQ, compression, width, output and limiter","Drive, delay and reverb","What the arp plays and when it starts","Random stutters, reverses, ratchets and more","The arp's own filter, crush, pump, echo and reverb",
            "Load, trim and mix the oneshots","Shape the sound of one oneshot","The step row, key and scale","Save and load everything","Oneshot count, locks, colours and more"};
        const int icons[]={sliders,bolt,wave,die,note,sample,layers,steps,folder,gear},tints[]={2,1,0,3,2,0,3,1,0,2};
        for(int i=0;i<pages;++i){
            auto& t=tabs[(size_t)i];
            key(bottom,t,names[i],{3+104*(i%5),3+45*(i/5),104,48},icons[i],tints[i],tips[i],[this,i]{change(i);});
            t.tab=t.small=true;t.size=16.5f;
        }
        key(bottom,randomAll,"Random",{523,3,109,93},die,3,"Rolls every setting on this screen: FX, Chaos, Tone and Sound. The arp, Master and Input stay put. Right-click to go back.",[this]{rollSettings();});
        randomAll.small=true;randomAll.size=18;
        randomAll.onRight=[this]{undoRoll();};
        const int c=contentTop;
        // Master and FX are ArpShot Fx's own stages
        static constexpr const char* titles[]={"Low","Mid","High","Comp","Width","Output","Drive","Delay time","Feedback","Delay","Room size","Reverb"};
        for(int i=0;i<12;++i){
            auto& k=lower[(size_t)i];auto& s=specs[i];
            k.tint=i%4;k.titleSize=22;k.valueSize=24;
            k.title=titles[i];k.setName(titles[i]);k.setTitle(titles[i]);
            k.arp=&arp;k.lockId=s.id;k.host=p.controls.getParameter(s.id);
            k.touched=[this,&k]{choose(k);};
            k.setBounds(8+206*(i%3),c+2+(i<6?160:189)*((i/3)%2),207,i<6?161:189);
            attach[(size_t)i]=std::make_unique<State::SliderAttachment>(p.controls,s.id,k);
            k.textFromValueFunction=[i](double v){return String(v,specs[i].units[1]=='d'?1:0)+specs[i].units;};
            k.setDoubleClickReturnValue(true,s.initial);
            onPage(i<6?pMaster:pFx,k);
        }
        key(bottom,limit,"Limiter off",{8,c+324,619,54},shield,3,"Keeps sample peaks at or below -1 dBFS",{});
        limit.size=22;
        limit.setClickingTogglesState(true);
        limitAttach=std::make_unique<State::ButtonAttachment>(p.controls,"protect",limit);
        onPage(pMaster,limit);
        // Input
        const char* inNames[]={"Source","Chord","Mix","Input","Threshold","Hold","Length","Spray"};
        for(int i=0;i<8;++i) dial(pInput,psp::inputKnobs[i].id,inNames[i],i,{6+156*(i%4),c+2+189*(i/4),156,189},20);
        // Chaos and Tone, with their quick settings on top
        struct Quick{const char* name;float v[12];};
        static const Quick chaosSets[]={{"Off",{0,35,25,30,35,15,15,25,12,50,30,10}},{"Tame",{45,20,15,25,35,0,5,0,0,40,20,5}},{"Wild",{75,45,40,45,55,25,20,40,20,75,45,12}},{"Melt",{100,70,55,60,80,60,70,75,45,100,70,20}}};
        static const Quick toneSets[]={{"Clean",{20000,0,0,0,0,100,0,6,35,0,50,0}},{"Space",{9000,10,0,0,0,150,0,8,62,38,88,45}},{"Lo-Fi",{3800,25,0,35,52,70,20,4,30,12,30,12}},{"Club",{14000,20,0,30,0,120,75,6,40,18,45,14}},{"Radio",{1700,55,2,60,30,40,0,1,20,8,20,5}}};
        auto quick=[&](int page,const Quick* set,int count,const psp::KnobInfo* info){
            const int w=622/(count+1);
            for(int i=0;i<count;++i) add(page,set[i].name,{6+w*i,c,w,42},-1,0,"",[this,set,i,info]{for(int k=0;k<12;++k) if(!arp.isLocked(info[k].id)) put(info[k].id,set[i].v[k]);});
            add(page,"Roll",{6+w*count,c,w,42},die,3,"Random settings for this page",[this,info]{for(int k=0;k<12;++k) if(!arp.isLocked(info[k].id)) put(info[k].id,psp::rollKnob(info[k],Random::getSystemRandom()));});
        };
        quick(pChaos,chaosSets,4,psp::chaosKnobs);
        quick(pTone,toneSets,5,psp::fxKnobs);
        const char* chaosNames[]={"Amount","Stutter","Reverse","Octaves","Ratchet","Tape stop","Drift","Slice","Half time","Panner","Scramble","Drops"};
        const char* toneNames[]={"Cutoff","Reso","Filter","Drive","Crush","Width","Pump","Echo time","Echo fb","Echo","Room","Reverb"};
        for(int i=0;i<12;++i){
            const Rectangle<int> r(6+156*(i%4),c+42+112*(i/4),156,113);
            dial(pChaos,psp::chaosKnobs[i].id,chaosNames[i],i,r,16);
            dial(pTone,psp::fxKnobs[i].id,toneNames[i],i,r,16);
        }
        // Samples and Sound share the slot chooser
        for(int page:{(int)pSamples,(int)pSound}){
            add(page,"<",{6,c,50,42},-1,0,"Previous oneshot",[this]{pickSlot((slot+arp.slotCount()-1)%arp.slotCount());});
            add(page,">",{page==pSamples?256:300,c,50,42},-1,0,"Next oneshot",[this]{pickSlot((slot+1)%arp.slotCount());});
            auto& h=headings[page==pSamples?0:1];
            h.setBounds(56,c,page==pSamples?200:244,42);
            onPage(page,h);
        }
        add(pSamples,"-",{340,c,46,42},-1,0,"One slot fewer. Its sample is kept.",[this]{put("slots",jmax(1.f,value("slots")-1));pickSlot(jmin(slot,arp.slotCount()-1));});
        headings[2].setBounds(386,c,194,42);
        onPage(pSamples,headings[2]);
        add(pSamples,"+",{580,c,46,42},-1,0,"One slot more",[this]{put("slots",jmin((float)psp::maxSlots,value("slots")+1));});
        waveform.setBounds(4,c+42,627,128);
        waveform.browse=[this]{browse();};
        onPage(pSamples,waveform);
        loadKey=&add(pSamples,"Load",{6,c+170,104,44},folder,0,"Choose a file",[this]{browse();});
        clearKey=&add(pSamples,"Clear",{110,c+170,104,44},-1,0,"Empty this slot",[this]{arp.clearSlot(slot);});
        playKey=&add(pSamples,"Play",{214,c+170,104,44},play,2,"Hear this oneshot",[this]{arp.previewRequest=arp.previewPos.load()>=0?-2:slot;});
        muteKey=&add(pSamples,"Mute",{318,c+170,104,44},-1,0,"Silence this oneshot",[this]{flip("mute"+String(slot+1));});
        reverseKey=&add(pSamples,"Reverse",{422,c+170,104,44},-1,0,"Play it backwards",[this]{flip("reverse"+String(slot+1));});
        add(pSamples,"Reset",{526,c+170,102,44},-1,0,"Undo the trimming",[this]{arp.resetEdit(slot);waveform.reset();});
        const char* editIds[]={"root","vol","start","end","fadein","fadeout"};
        const char* editNames[]={"Root","Volume","Start","End","Fade in","Fade out"};
        for(int i=0;i<6;++i) slotDials.push_back({&dial(pSamples,slotId(editIds[i],0),editNames[i],i,{6+104*i,c+214,104,166},17),editIds[i],editNames[i]});
        add(pSound,"Mute",{400,c,110,42},-1,0,"Silence this oneshot",[this]{flip("mute"+String(slot+1));}).setName("Mute sound");
        muteKey2=buttons.back().get();
        add(pSound,"Reset",{514,c,113,42},-1,0,"Back to the plain sound",[this]{arp.resetSound(slot);});
        const char* soundNames[]={"Pan","Fine","Low cut","High cut","Drive","Plays","Late","Touch","Attack","Release","Spread","Start rnd"};
        for(int i=0;i<12;++i) slotDials.push_back({&dial(pSound,String(psp::soundKnobs[i].id)+"1",soundNames[i],i,{6+156*(i%4),c+42+112*(i/4),156,113},16),psp::soundKnobs[i].id,soundNames[i]});
        // Steps
        syncKey=&add(pSteps,"Sync: Song",{6,c,176,42},-1,0,"Song: steps follow the DAW. Key: steps restart when you play.",[this]{flip("sync");});
        latchKey=&add(pSteps,"Latch",{182,c,146,42},-1,0,"Keep playing after you let go",[this]{flip("latch");});
        add(pSteps,"Roll",{328,c,150,42},die,3,"Random step row",[this]{grid.shuffle();});
        add(pSteps,"Reset",{478,c,150,42},-1,0,"Clear the step row",[this]{grid.clear();});
        grid.setBounds(3,c+42,629,180);
        onPage(pSteps,grid);
        const char* stepIds[]={"steps","chance","human","key","scale","transpose"};
        const char* stepNames[]={"Steps","Chance","Humanize","Key","Scale","Transpose"};
        for(int i=0;i<6;++i) dial(pSteps,stepIds[i],stepNames[i],i,{6+104*i,c+222,104,158},16);
        grid.hostSide=[this](const String& id){return p.hostSide(id);};
        auto menu=[this](Tile& t,std::function<AudioProcessorParameter*()> which){t.onRight=[&t,which]{lcd::parameterMenu(t,which(),nullptr,{});};};
        menu(power,[this]{return p.controls.getParameter("core");});
        menu(limit,[this]{return p.controls.getParameter("protect");});
        menu(*syncKey,[this]{return p.hostSide("sync");});
        menu(*latchKey,[this]{return p.hostSide("latch");});
        menu(*muteKey,[this]{return p.hostSide("mute"+String(slot+1));});
        menu(*muteKey2,[this]{return p.hostSide("mute"+String(slot+1));});
        menu(*reverseKey,[this]{return p.hostSide("reverse"+String(slot+1));});
        // Presets
        presetList.setBounds(4,c+2,627,238);
        onPage(pPresets,presetList);
        headings[3].say("Name");headings[3].setBounds(8,c+244,78,46);
        onPage(pPresets,headings[3]);
        entry.setBounds(90,c+248,530,38);
        entry.setFont(font(22));
        entry.setInputRestrictions(40);
        entry.setSelectAllWhenFocused(true);
        entry.setIndents(10,5);
        entry.setColour(TextEditor::backgroundColourId,Colours::white);
        entry.setColour(TextEditor::textColourId,ink);
        entry.setColour(TextEditor::outlineColourId,Colour(0xffb7c2cf));
        entry.setColour(TextEditor::focusedOutlineColourId,mint);
        entry.setColour(TextEditor::highlightColourId,Colour(0xffbdf1e3));
        entry.onReturnKey=[this]{savePreset();};
        entry.onEscapeKey=[this]{giveAwayKeyboardFocus();};
        entry.onTextChange=[this]{sure=false;saveKey->setButtonText("Save");};
        onPage(pPresets,entry);
        saveKey=&add(pPresets,"Save",{6,c+294,124,52},folder,2,"Save everything under this name",[this]{savePreset();});
        deleteKey=&add(pPresets,"Delete",{130,c+294,124,52},-1,0,"Moves the loaded preset to the recycle bin",[this]{
            if(!presets.onDisk()) return;
            if(!removing){removing=true;deleteKey->setButtonText("Sure?");return;}
            presets.remove();
        });
        add(pPresets,"Init",{254,c+294,124,52},-1,0,"Start again from a blank preset",[this]{presets.go("INIT");});
        add(pPresets,"<",{378,c+294,62,52},-1,0,"Previous preset",[this]{presets.step(-1);});
        add(pPresets,">",{440,c+294,62,52},-1,0,"Next preset",[this]{presets.step(1);});
        add(pPresets,"Files",{502,c+294,126,52},folder,0,"Show the preset files",[this]{auto f=psp::ArpProcessor::presetFolder();f.createDirectory();f.revealToUser();});
        // Setup
        lockKey=&add(pSetup,"Lock mode",{6,c+2,207,56},lock,1,"Click settings to lock them. The random buttons and presets skip locked ones. Right-clicking a setting also has Lock.",[this]{arp.lockMode=!arp.lockMode;top.repaint();bottom.repaint();});
        add(pSetup,"Unlock all",{213,c+2,207,56},-1,0,"Remove every lock",[this]{arp.clearLocks();top.repaint();bottom.repaint();});
        arpLimitKey=&add(pSetup,"Arp limiter",{420,c+2,207,56},shield,3,"A second limiter, right after the arp",[this]{flip("limit");});
        menu(*arpLimitKey,[this]{return p.hostSide("limit");});
        chordKey=&add(pSetup,"Test chord",{6,c+60,207,56},play,2,"Holds a chord so you can hear the arp",[this]{arp.running=!arp.running.load();});
        add(pSetup,"Reset arp dials",{213,c+60,207,56},-1,0,"Puts the eight dials on the top screen back",[this]{for(auto& k:upper) if(!k.shut()) k.setValue(k.getDoubleClickReturnValue(),sendNotificationSync);});
        stickKey=&add(pSetup,"Stick: Dial",{420,c+60,207,56},-1,0,"What the circle pad does: turn the last dial, or steer the filter and chaos",[this]{padChaos=!padChaos;});
        dial(pSetup,"slots","Oneshots",0,{6,c+118,156,150},19);
        light.titleSize=light.valueSize=19;light.tint=1;light.title="Brightness";light.setName("Brightness");light.setTitle("Brightness");
        light.setRange(40,100,1);light.setDoubleClickReturnValue(true,100);
        light.words=[](double v){return String(roundToInt(v))+"%";};
        light.onValueChange=[this]{arp.brightness=(float)light.getValue()*.01f;top.repaint();bottom.repaint();};
        light.touched=[this]{choose(light);};
        light.setBounds(162,c+118,156,150);
        onPage(pSetup,light);
        headings[4].say("Window size");headings[4].setBounds(322,c+122,305,34);onPage(pSetup,headings[4]);
        const int sizes[]={760,1000,1300};const char* sizeNames[]={"Small","Medium","Large"};
        for(int i=0;i<3;++i) add(pSetup,sizeNames[i],{322+102*i,c+158,102,54},-1,0,"",[this,w=sizes[i]]{setSize(w,w*1323/1500);});
        headings[5].say("Console color");headings[5].setBounds(8,c+272,300,40);onPage(pSetup,headings[5]);
        swatches.setBounds(312,c+268,316,48);
        swatches.pick=[this](int i){p.colour=i;if(i==6) change(pColour); else notify();};
        onPage(pSetup,swatches);
        bootKey=&add(pSetup,"Boot video",{6,c+322,207,50},play,0,"When the boot video plays: the first time you open the plugin in a project, every time, or never",[this]{
            const int m=(intro::mode("ArpShotFx")+1)%3;intro::choose("ArpShotFx",m);bootKey->setButtonText(String("Boot: ")+intro::label(m));});
        bootKey->setButtonText(String("Boot: ")+intro::label(intro::mode("ArpShotFx")));
        darkKey=&add(pSetup,"Dark mode",{213,c+322,207,50},-1,0,"A darker screen",[this]{
            p.dark=!p.dark.load();dress();
            auto s=intro::settings("ArpShotFx");s->setValue("dark",p.dark.load());s->save();
            notify();
        });
        add(pSetup,"Color wheel",{420,c+322,207,50},-1,0,"Mix your own color for the console, or type a hex code",[this]{p.colour=6;change(pColour);});
        // The colour wheel
        headings[6].say("Console color");headings[6].setBounds(8,c+4,240,44);onPage(pColour,headings[6]);
        add(pColour,"Done",{500,c+2,127,46},-1,0,"Back to Setup",[this]{change(pSetup);});
        mixer.font=[](float s){return lcd::font(s);};
        mixer.setBounds(22,c+60,596,300);
        mixer.changed=[this](Colour k){p.ownColour=k.getARGB();p.colour=6;};
        mixer.settled=[this]{auto s=intro::settings("ArpShotFx");s->setValue("colour",String::toHexString((int)p.ownColour.load()));s->save();notify();};
        onPage(pColour,mixer);
    }
    // ---- oneshots
    bool filled(int i){std::vector<float> q;String n;arp.getDisplay(i,q,n);return n.isNotEmpty();}
    void pickSlot(int i){
        slot=jlimit(0,jmax(0,arp.slotCount()-1),i);
        waveform.slot=slot;waveform.reset();
        for(size_t k=0;k<slotDials.size();++k){auto& d=slotDials[k];link(*d.knob,slotId(d.id,slot),d.name,(int)k);}
        const bool live=slot==0;
        loadKey->setEnabled(!live);clearKey->setEnabled(!live);playKey->setEnabled(!live);
        for(size_t k=2;k<6;++k){slotDials[k].knob->setEnabled(!live);slotDials[k].knob->setAlpha(live?.4f:1.f);}
        bottom.repaint();
    }
    void take(int to,const File& f){
        lastFolder()=f.getParentDirectory();
        if(arp.load(to,f,true)) notify(); else presets.say("Can't read "+f.getFileName());
    }
    static File& lastFolder(){static File f;return f;}
    void browse(){
        if(slot==0) return;
        chooser=std::make_unique<FileChooser>("Pick a oneshot",lastFolder(),"*.wav;*.aif;*.aiff;*.mp3;*.flac;*.ogg");
        chooser->launchAsync(FileBrowserComponent::openMode|FileBrowserComponent::canSelectFiles,
            [safe=Component::SafePointer<DualEditor>(this),to=slot](const FileChooser& c){
                if(safe!=nullptr&&c.getResult().existsAsFile()){safe->take(to,c.getResult());safe->pickSlot(to);}
            });
    }
    // ---- presets
    void savePreset(){
        const auto wanted=psp::PresetBook::clean(entry.getText());
        if(wanted.isEmpty()){presets.say("Pick another name");return;}
        if(psp::PresetBook::fileFor(wanted).existsAsFile()&&wanted!=arp.presetName&&!sure){sure=true;saveKey->setButtonText("Replace?");return;}
        giveAwayKeyboardFocus();
        shownPreset={};
        presets.save(wanted);
    }
    void syncPresets(){
        presetKey.setButtonText(presets.title());
        presetList.sync();
        if(shownPreset!=arp.presetName){
            shownPreset=arp.presetName;
            sure=removing=false;
            saveKey->setButtonText("Save");deleteKey->setButtonText("Delete");
            entry.setText(presets.onDisk()?arp.presetName:presets.freeName(),false);
            presetList.show();
        }
        deleteKey->setEnabled(presets.onDisk());
    }
    // ---- randomize
    // The settings screen: FX, Chaos, Tone and Sound. The arp stays as it is.
    void rollSettings(){
        undoSettings=psp::rollEverything(arp,2);
        fxBefore.clear();
        auto& r=Random::getSystemRandom();
        // The FX page joins in at sensible amounts. Master and Input stay as you set them.
        auto roll=[&](const char* id,float v){
            if(arp.isLocked(id)) return;
            auto* q=p.controls.getParameter(id);
            fxBefore.emplace_back(id,q->getValue());
            q->beginChangeGesture();q->setValueNotifyingHost(q->convertTo0to1(v));q->endChangeGesture();
        };
        roll("drive",r.nextInt(2)?9.f*r.nextFloat():0.f);
        roll("time",60.f+560.f*r.nextFloat());
        roll("feedback",10.f+50.f*r.nextFloat());
        roll("echo",r.nextInt(3)?45.f*r.nextFloat():0.f);
        roll("room",100.f*r.nextFloat());
        roll("space",r.nextInt(3)?45.f*r.nextFloat():0.f);
    }
    static void send(AudioProcessorParameter* q,float v){q->beginChangeGesture();q->setValueNotifyingHost(v);q->endChangeGesture();}
    void putBack(std::vector<std::pair<String,float>>& list){for(auto& b:list) send(param(b.first),b.second);list.clear();}
    void undoRoll(){
        putBack(undoSettings);
        for(auto& b:fxBefore) send(p.controls.getParameter(b.first),b.second);
        fxBefore.clear();
    }
    // ---- console buttons
    enum {home,up,down,left,right,x,y,a,b,start,select,powerPad,padCount};
    void buildPads(){
        static const int spots[padCount][4]={{734,1254,138,94},{179,686,68,68},{179,804,68,68},{120,746,62,68},{244,746,62,68},
            {1347,396,90,90},{1267,476,90,90},{1426,476,90,90},{1347,556,90,90},{1284,790,64,64},{1284,894,64,64},{1277,1168,80,80}};
        static const char* tips[]={"Next console color","Previous pattern","Next pattern","Previous page","Next page","Next rate","Limiter on or off","Next preset","Previous preset",
            "Play or stop a test chord","Next mode","Arp on or off"};
        for(int i=0;i<padCount;++i){
            auto& k=pads[(size_t)i];
            console.addAndMakeVisible(k);
            k.setBounds({spots[i][0],spots[i][1],spots[i][2],spots[i][3]});
            k.setTitle(tips[i]);k.setTooltip(tips[i]);
            if(i>=up&&i<=right) k.corner=9;
            k.onClick=[this,i]{pressed(i);};
        }
    }
    void step(int list,int d){
        auto& c=lists[(size_t)list];
        if(const int n=c.getNumItems()) c.setSelectedItemIndex((c.getSelectedItemIndex()+d+n)%n,sendNotificationSync);
    }
    void pressed(int i){
        if(boot.isVisible()){boot.stop();return;}
        if(i==home){p.colour=(p.colour.load()+1)%7;notify();}
        if(i==up||i==down) step(1,i==up?-1:1);
        if(i==left||i==right) change((jmin(p.tab.load(),(int)pSetup)+(i==left?-1:1)+pages)%pages);
        if(i==x) step(0,1);
        if(i==select) step(2,1);
        if(i==y) limit.triggerClick();
        if(i==a||i==b) presets.step(i==a?1:-1);
        if(i==start) arp.running=!arp.running.load();
        if(i==powerPad) power.triggerClick();
    }
    void change(int page){p.tab=page;notify();}
    void notify(){
        p.updateHostDisplay(AudioProcessorListener::ChangeDetails().withNonParameterStateChanged(true));
        timerCallback();
    }
    // Repaints the blue plastic in any colour, keeping its light and shade.
    void paintOwn(Colour to){
        Image::BitmapData px(shell,Image::BitmapData::readWrite);
        const float b[]={to.getFloatRed(),to.getFloatGreen(),to.getFloatBlue()},top=jmax(.02f,b[0],b[1],b[2]);
        const float deep=jlimit(0.f,1.f,1-wheel::light(to)*1.8f);
        for(int yy=0;yy<px.height;++yy) for(int xx=0;xx<px.width;++xx){
            auto* q=reinterpret_cast<PixelARGB*>(px.getPixelPointer(xx,yy));
            if(q->getAlpha()==0) continue;
            const float r=q->getRed(),gr=q->getGreen(),bl=q->getBlue(),v=jmax(r,gr,bl),low=jmin(r,gr,bl);
            if(v<=0||bl<v-1) continue;
            const float sat=(v-low)/v,mix=jlimit(0.f,1.f,(sat-.16f)*9.f);
            if(mix<=0){
                // the house on the home button would vanish on a very light shell
                const float ux=(float)xx*1600/(float)px.width,uy=(float)yy*1416/(float)px.height;
                if(wheel::light(to)>.72f&&ux>776&&ux<828&&uy>1276&&uy<1330) q->setARGB((uint8)q->getAlpha(),(uint8)(r*.36f),(uint8)(gr*.37f),(uint8)(bl*.40f));
                continue;
            }
            const float s=jmin(1.f,v/222.f),pale=jlimit(0.f,1.f,(.78f-sat)/.78f)*(.42f-.16f*deep);
            float out[3];
            for(int c=0;c<3;++c){
                float x=b[c]*s*std::pow(jmax(.02f,b[c]/top),(1-s)*1.1f);
                x+=deep*.07f*(1-s);
                out[c]=(x+(1-x)*pale*s)*255.f;
            }
            q->setARGB((uint8)q->getAlpha(),(uint8)jlimit(0,255,roundToInt(r+(out[0]-r)*mix)),(uint8)jlimit(0,255,roundToInt(gr+(out[1]-gr)*mix)),(uint8)jlimit(0,255,roundToInt(bl+(out[2]-bl)*mix)));
        }
    }
    // Day or night on both screens.
    void dress(){
        shownDark=p.dark.load();
        lcd::setNight(shownDark);
        look.tune();
        const Colour field(shownDark?0xff141922:0xffffffff),edge(shownDark?0xff465264:0xffb7c2cf);
        entry.setColour(TextEditor::backgroundColourId,field);
        entry.setColour(TextEditor::textColourId,lcd::ink);
        entry.setColour(TextEditor::outlineColourId,edge);
        entry.setColour(TextEditor::highlightColourId,Colour(shownDark?0xff2a5b52:0xffbdf1e3));
        entry.setColour(TextEditor::highlightedTextColourId,lcd::ink);
        entry.applyColourToAllText(lcd::ink);
        mixer.style(lcd::ink,edge,field,lcd::mint,24);
        if(darkKey!=nullptr) darkKey->setToggleState(shownDark,dontSendNotification);
        top.repaint();bottom.repaint();
    }
    // Blue, pink, green, purple, graphite, red, as before. Only the plastic changes.
    void recolour(int index){
        if(sketched&&sketch.isNull()) sketch=original.rescaled(original.getWidth()*2/5,original.getHeight()*2/5,Graphics::mediumResamplingQuality).convertedToFormat(Image::ARGB);
        shell=(sketched?sketch:original).createCopy();
        if(index==0) return;
        if(index==6){paintOwn(Colour(painted));return;}
        Image::BitmapData px(shell,Image::BitmapData::readWrite);
        const float hues[]={0,.95f,.41f,.76f,0,.02f};
        const auto to=Colour::fromHSV(hues[index],1.f,1.f,1.f);
        const float rgb[]={to.getFloatRed(),to.getFloatGreen(),to.getFloatBlue()};
        const float keep=index==1?.58f:index==2?.80f:index==3?.72f:index==4?.05f:.94f,light=index==4?.40f:index==2?.84f:.96f;
        for(int yy=0;yy<px.height;++yy) for(int xx=0;xx<px.width;++xx){
            auto* q=reinterpret_cast<PixelARGB*>(px.getPixelPointer(xx,yy));
            const int alpha=q->getAlpha();
            if(alpha==0) continue;
            const float r=q->getRed(),gr=q->getGreen(),bl=q->getBlue(),v=jmax(r,gr,bl),low=jmin(r,gr,bl);
            if(v<=0||bl<v-1) continue;
            const float sat=(v-low)/v,mix=jlimit(0.f,1.f,(sat-.16f)*9.f);   // leaves the grey stick and lens alone
            if(mix<=0) continue;
            const float s=sat*keep;
            float out[3];
            for(int c=0;c<3;++c) out[c]=v*light*(1.f-s*(1.f-rgb[c]));
            q->setARGB((uint8)alpha,(uint8)(r+(out[0]-r)*mix),(uint8)(gr+(out[1]-gr)*mix),(uint8)(bl+(out[2]-bl)*mix));
        }
    }
    void turnStick(){
        const float push=stick.push();
        if(padChaos){
            if(stick.lean==juce::Point<float>()) return;
            auto nudge=[this](const char* id,float by){if(std::abs(by)<.0015f) return;auto* q=param(id);q->setValueNotifyingHost(jlimit(0.f,1.f,q->getValue()+by));};
            nudge("fxcut",stick.lean.x/lcd::Stick::reach*.02f);
            nudge("camt",-stick.lean.y/lcd::Stick::reach*.02f);
            return;
        }
        if(std::abs(push)<=.12f||picked==nullptr||!picked->isEnabled()){carry=0;return;}
        // small ranges move a step at a time
        carry+=push*.014;
        const double was=picked->getValue(),at=picked->valueToProportionOfLength(was),to=jlimit(0.,1.,at+carry);
        auto* q=arp.params.getParameter(picked->lockId);
        const int n=q!=nullptr?listLength(*q):0;
        if(n>1&&std::abs(carry)*(n-1)<1) return;
        picked->setValue(picked->proportionOfLengthToValue(n>1?std::round(to*(n-1))/(n-1):to),sendNotificationSync);
        if(picked->getValue()!=was||to<=0||to>=1) carry=0;
    }
    static int listLength(RangedAudioParameter& q){
        const auto r=q.getNormalisableRange();
        return r.interval>=1&&r.end-r.start<100?roundToInt(r.end-r.start)+1:0;
    }
    void light_(Tile* t,bool on){if(t->getToggleState()!=on) t->setToggleState(on,dontSendNotification);}
    void timerCallback() override{
        const int page=p.tab.load();
        if(page!=lastPage){
            for(int i=0;i<pages;++i) tabs[(size_t)i].setToggleState(page==i||(page==pColour&&i==pSetup),dontSendNotification);
            for(auto& m:members) m.first->setVisible(m.second==page);
            lastPage=page;
            if(page==pColour) mixer.set(Colour(p.ownColour.load()));
            bottom.repaint();
        }
        if(shownDark!=p.dark.load()) dress();
        const unsigned own=p.ownColour.load();
        const bool rough=p.colour.load()==6&&mixer.busy();
        if(current!=p.colour.load()||(current==6&&(painted!=own||(sketched&&!rough)))){
            current=p.colour.load();painted=own;sketched=rough;swatches.current=current;swatches.own=Colour(own);swatches.repaint();recolour(current);backdrop=Image();repaint();}
        if(slot>=arp.slotCount()) pickSlot(arp.slotCount()-1);
        power.setButtonText(power.getToggleState()?"ARP ON":"ARP OFF");
        limit.setButtonText(limit.getToggleState()?"Limiter on, -1 dB":"Limiter off");
        const String n(slot+1);
        light_(muteKey,value("mute"+n)>.5f);light_(muteKey2,value("mute"+n)>.5f);
        light_(reverseKey,value("reverse"+n)>.5f);
        light_(latchKey,value("latch")>.5f);light_(arpLimitKey,value("limit")>.5f);
        light_(lockKey,arp.lockMode);light_(chordKey,arp.running.load());
        syncKey->setButtonText(value("sync")>.5f?"Sync: Key":"Sync: Song");
        stickKey->setButtonText(padChaos?"Stick: Chaos":"Stick: Dial");
        playKey->setButtonText(arp.previewPos.load()>=0?"Stop":"Play");
        const auto which=slot==0?String("1  Live input"):"Oneshot "+n;
        headings[0].say(which);headings[1].say(which);
        headings[2].say(String(arp.slotCount())+(arp.slotCount()==1?" slot":" slots"));
        if(!light.isMouseButtonDown()) light.setValue(arp.brightness.load()*100,dontSendNotification);
        auto follow=[this](Knob& k){if(!k.isMouseButtonDown()) k.setValue(param(k.lockId)->getValue(),dontSendNotification);};
        for(auto& k:upper) follow(k);
        for(auto& k:dials) if(k->isVisible()) follow(*k);
        const char* ids[]={"rate","pattern","mode"};
        for(int i=0;i<3;++i) if(!lists[(size_t)i].isPopupActive()) lists[(size_t)i].setSelectedId(roundToInt(value(ids[i]))+1,dontSendNotification);
        turnStick();
        presets.tick();
        if(!isShowing()) return;
        if(page==pSamples) waveform.tick();
        if(page==pSteps) grid.tick();
        if(top.tick()) top.repaint(lcd::Upper::scope().toNearestInt().expanded(4));
    }
    DualFX& p;
    psp::ArpProcessor& arp;
    lcd::HomeLook look;
    SharedResourcePointer<lcd::FontHolder> keepFont;
    Component console;
    lcd::Upper top;
    lcd::Display bottom;
    crisp::Fitted fitted;
    intro::Player boot{BinaryData::IntroFx_bin,BinaryData::IntroFx_binSize};
    // The lower screen stays blank while the video plays above it.
    struct Cover final:Component{
        Colour fill{Colours::white};
        std::function<void()> tap;
        void paint(Graphics& g) override{
            g.fillAll(fill);
            lcd::type(g,"Touch to skip",getLocalBounds().toFloat(),24,Colours::black.withAlpha(.35f),Justification::centred);
        }
        void mouseDown(const MouseEvent&) override{if(tap) tap();}
    } cover;
    lcd::Tile *bootKey=nullptr,*darkKey=nullptr;
    wheel::Wheel mixer;
    Image sketch;
    unsigned painted=0;
    bool sketched=false,shownDark=false;
    Image original,shell,backdrop;
    float backdropScale=0;
    int lastPage=-1,current=-1,slot=0;
    double carry=0;
    bool ready=false,padChaos=false,sure=false,removing=false;
    psp::PresetBook presets{arp};
    lcd::Wave waveform{arp};
    lcd::Steps grid{arp};
    lcd::PresetList presetList{presets};
    lcd::Swatches swatches;
    std::array<lcd::Heading,7> headings;
    TextEditor entry;
    String shownPreset;
    std::vector<std::pair<Component*,int>> members;
    std::array<Knob,8> upper;
    std::array<Knob,12> lower;
    Knob light;
    std::vector<std::unique_ptr<Knob>> dials;
    std::vector<std::unique_ptr<Tile>> buttons;
    struct SlotDial{Knob* knob;String id,name;};
    std::vector<SlotDial> slotDials;
    Knob* picked=nullptr;
    std::array<lcd::List,3> lists;
    std::array<Tile,pages> tabs;
    Tile power,limit,random,presetKey,randomAll;
    Tile *loadKey{},*clearKey{},*playKey{},*muteKey{},*muteKey2{},*reverseKey{},*syncKey{},*latchKey{},*saveKey{},*deleteKey{},*lockKey{},*arpLimitKey{},*chordKey{},*stickKey{};
    std::vector<std::pair<String,float>> undoArp,undoSettings,fxBefore;
    lcd::Stick stick;
    std::array<lcd::Pad,padCount> pads;
    std::array<std::unique_ptr<State::SliderAttachment>,12> attach;
    std::unique_ptr<State::ButtonAttachment> coreAttach,limitAttach;
    std::unique_ptr<FileChooser> chooser;
    TooltipWindow tips{this,700};
};
