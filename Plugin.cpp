#include <juce_audio_utils/juce_audio_utils.h>
#include <BinaryData.h>
#include <array>
#include <map>
#include <memory>
#include "ArpEngine.h"
using namespace juce;
using State = AudioProcessorValueTreeState;
struct Spec { const char* id; const char* label; float low, high, initial; const char* units; };
static constexpr Spec specs[]={
    {"bass","LOW",-12,12,0," dB"},{"mid","MID",-12,12,0," dB"},{"air","HIGH",-12,12,0," dB"},
    {"comp","COMP",0,100,0,"%"},{"width","WIDTH",0,200,100,"%"},{"trim","OUTPUT",-18,12,0," dB"},
    {"drive","DRIVE",0,24,0," dB"},{"time","TIME",30,900,275," ms"},{"feedback","FEED",0,85,28,"%"},
    {"echo","DELAY",0,100,0,"%"},{"room","SIZE",0,100,45,"%"},{"space","REVERB",0,100,0,"%"}
};
static State::ParameterLayout layout(){
    State::ParameterLayout l;
    for(auto& s:specs)
        l.add(std::make_unique<AudioParameterFloat>(ParameterID{s.id,1},s.label,
            NormalisableRange<float>(s.low,s.high,s.units[1]=='d'?.1f:1.f),s.initial));
    l.add(std::make_unique<AudioParameterBool>(ParameterID{"protect",1},"Ceiling -1 dB",false));
    l.add(std::make_unique<AudioParameterBool>(ParameterID{"core",1},"PSP engine",true));
    return l;
}
#include "Intro.h"
#include "Wheel.h"
// Shows one of the built-in arp's settings to the DAW, so it can be automated from outside.
struct Mirror final:RangedAudioParameter,AudioProcessorParameter::Listener{
    explicit Mirror(RangedAudioParameter& q):RangedAudioParameter(ParameterID{"arp_"+q.getParameterID(),1},"Arp "+q.getName(100),
        AudioProcessorParameterWithIDAttributes().withLabel(q.getLabel())),ranged(q),inner(q){inner.addListener(this);}
    void detach(){inner.removeListener(this);}
    const NormalisableRange<float>& getNormalisableRange() const override{return ranged.getNormalisableRange();}
    float getValue() const override{return inner.getValue();}
    void setValue(float v) override{
        writer=Thread::getCurrentThreadId();
        inner.setValue(v);
        inner.sendValueChangedMessageToListeners(v);
        writer=Thread::ThreadID{};
    }
    float getDefaultValue() const override{return inner.getDefaultValue();}
    int getNumSteps() const override{return inner.getNumSteps();}
    bool isDiscrete() const override{return inner.isDiscrete();}
    bool isBoolean() const override{return inner.isBoolean();}
    String getText(float v,int n) const override{return inner.getText(v,n);}
    float getValueForText(const String& t) const override{return inner.getValueForText(t);}
    StringArray getAllValueStrings() const override{return inner.getAllValueStrings();}
private:
    void parameterValueChanged(int,float v) override{if(writer.load()!=Thread::getCurrentThreadId()) sendValueChangedMessageToListeners(v);}
    void parameterGestureChanged(int,bool on) override{if(on) beginChangeGesture(); else endChangeGesture();}
    RangedAudioParameter& ranged;
    AudioProcessorParameter& inner;
    std::atomic<Thread::ThreadID> writer{Thread::ThreadID{}};
};
class DualFX final:public AudioProcessor,private AudioProcessorListener {
public:
    State controls{*this,nullptr,"Dual",layout()};
    std::atomic<int> tab{0},colour{0};
    std::atomic<float> peaks[2]{};
    std::array<std::atomic<float>,128> trace{};
    std::atomic<int> cursor{0};
    const std::unique_ptr<psp::ArpProcessor> engine=std::make_unique<psp::ArpProcessor>();
    std::atomic<int> width{1000};
    std::atomic<bool> introShown{false},dark{false};
    std::atomic<unsigned> ownColour{wheel::firstColour};   // the console colour when it is number 6
    intro::Sound introSound{BinaryData::IntroFx_ogg,BinaryData::IntroFx_oggSize};
    DualFX():AudioProcessor(BusesProperties().withInput("Input",AudioChannelSet::stereo(),true)
                                           .withOutput("Output",AudioChannelSet::stereo(),true)){
        for(auto& a:trace) a.store(0);
        {
            auto s=intro::settings("ArpShotFx");
            dark=s->getBoolValue("dark",false);
            ownColour=(unsigned)s->getValue("colour",String::toHexString((int)wheel::firstColour)).getHexValue32()|0xff000000u;
        }
        for(int i=0;i<12;++i) raw[i]=controls.getRawParameterValue(specs[i].id);
        for(auto* q:engine->getParameters())
            if(auto* own=dynamic_cast<RangedAudioParameter*>(q)){
                auto* m=new Mirror(*own);
                addParameter(m);
                mirrors[own->getParameterID()]=m;
            }
        engine->addListener(this);
        // Presets hold these pages too, under names of their own.
        engine->alsoCapture=[this](XmlElement& x){for(auto* id:ownIds()) x.setAttribute(String("dual_")+id,String(controls.getRawParameterValue(id)->load(),4));};
        engine->alsoApply=[this](const XmlElement* x){
            for(auto* id:ownIds()){
                if(engine->isLocked(id)) continue;
                auto* q=controls.getParameter(id);
                const String name=String("dual_")+id;
                const float to=x!=nullptr&&x->hasAttribute(name)?q->convertTo0to1((float)x->getDoubleAttribute(name)):q->getDefaultValue();
                if(std::abs(to-q->getValue())<1.0e-6f) continue;
                q->beginChangeGesture();q->setValueNotifyingHost(to);q->endChangeGesture();
            }
        };
        setLatencySamples(engine->getLatencySamples());
    }
    ~DualFX() override{for(auto& m:mirrors) m.second->detach();engine->removeListener(this);}
    // The DAW-facing parameter for one of the arp's settings.
    AudioProcessorParameter* hostSide(const String& id) const{const auto i=mirrors.find(id);return i!=mirrors.end()?i->second:nullptr;}
    static std::vector<const char*> ownIds(){
        std::vector<const char*> v;
        for(auto& s:specs) v.push_back(s.id);
        v.push_back("protect");
        return v;
    }
    bool isBusesLayoutSupported(const BusesLayout& b) const override{
        return b.getMainInputChannelSet()==AudioChannelSet::stereo() && b.getMainOutputChannelSet()==AudioChannelSet::stereo();
    }
    void prepareToPlay(double sr,int block) override{
        rate=sr;
        engine->setPlayConfigDetails(2,2,sr,block);
        engine->setNonRealtime(isNonRealtime());
        engine->prepareToPlay(sr,block);
        setLatencySamples(engine->getLatencySamples());
        delay.setSize(2,(int)sr+4); delay.clear(); write=0;
        reverb.setSampleRate(sr); reverb.reset();
        wet.setSize(2,jmax(1,block));
        envelope=0; limiter=1; low.fill(0); high.fill(0);
        for(int i=0;i<12;++i){
            values[i].reset(sr,.025);
            values[i].setCurrentAndTargetValue(raw[i]->load());
        }
        lowK=1.f-std::exp(-MathConstants<float>::twoPi*180.f/(float)sr);
        highK=1.f-std::exp(-MathConstants<float>::twoPi*4200.f/(float)sr);
        attack=1.f-std::exp(-1.f/(float)(sr*.008));
        release=1.f-std::exp(-1.f/(float)(sr*.115));
    }
    void releaseResources() override{
        engine->releaseResources();
    }
    void processBlock(AudioBuffer<float>& b,MidiBuffer& m) override{
        ScopedNoDenormals noDenormals;
        if(controls.getRawParameterValue("core")->load()>.5f){
            engine->setPlayHead(getPlayHead());
            engine->processBlock(b,m);
        }
        m.clear();
        if(b.getNumChannels()<2 || b.getNumSamples()==0) return;
        for(int j=0;j<12;++j) values[j].setTargetValue(raw[j]->load());
        const bool protect=controls.getRawParameterValue("protect")->load()>.5f;
        Reverb::Parameters settings;
        settings.roomSize=raw[10]->load()*.01f;
        settings.wetLevel=.32f; settings.dryLevel=0; settings.damping=.54f;
        reverb.setParameters(settings);
        float peak[2]={};
        for(int start=0;start<b.getNumSamples();start+=wet.getNumSamples()){
            int n=jmin(wet.getNumSamples(),b.getNumSamples()-start);
            float* lr[]={b.getWritePointer(0,start),b.getWritePointer(1,start)};
            for(int i=0;i<n;++i){
                float drive=Decibels::decibelsToGain(values[6].getNextValue());
                float lag=values[7].getNextValue()*.001f*(float)rate;
                float fb=values[8].getNextValue()*.01f,echo=values[9].getNextValue()*.01f;
                int size=delay.getNumSamples(), at=(write+size-(int)lag)%size;
                float frac=lag-(int)lag;
                for(int ch=0;ch<2;++ch){
                    float x=lr[ch][i];
                    if(drive>1.f){
                        float blend=jmin(1.f,drive-1.f);
                        x+=blend*(std::tanh(x*drive)/std::sqrt(drive)-x);
                    }
                    auto* line=delay.getWritePointer(ch);
                    float tap=line[at]+frac*(line[(at+size-1)%size]-line[at]);
                    line[write]=x+tap*fb;
                    lr[ch][i]=x+tap*echo;
                    wet.setSample(ch,i,lr[ch][i]);
                }
                write=(write+1)%size;
            }
            reverb.processStereo(wet.getWritePointer(0),wet.getWritePointer(1),n);
            for(int i=0;i<n;++i){
                float bass=Decibels::decibelsToGain(values[0].getNextValue());
                float mid=Decibels::decibelsToGain(values[1].getNextValue());
                float treble=Decibels::decibelsToGain(values[2].getNextValue());
                float comp=values[3].getNextValue()*.01f,width=values[4].getNextValue()*.01f;
                float gain=Decibels::decibelsToGain(values[5].getNextValue());
                float room=values[11].getNextValue()*.01f;
                for(int ch=0;ch<2;++ch){
                    float x=lr[ch][i]+room*wet.getSample(ch,i);
                    low[ch]+=lowK*(x-low[ch]); high[ch]+=highK*(x-high[ch]);
                    lr[ch][i]=mid*x+(bass-mid)*low[ch]+(treble-mid)*(x-high[ch]);
                }
                float centre=.5f*(lr[0][i]+lr[1][i]),side=.5f*width*(lr[0][i]-lr[1][i]);
                float level=std::abs(centre)+std::abs(side);
                envelope+=(level>envelope?attack:release)*(level-envelope);
                if(comp>0){
                    float over=jmax(0.f,Decibels::gainToDecibels(envelope)+30.f*comp);
                    gain*=Decibels::decibelsToGain(-over*comp*.85f);
                }
                limiter=protect?jmin(limiter+release*(1.f-limiter),.8912509f/jmax(.000001f,level*gain)):1.f;
                gain*=limiter;
                lr[0][i]=(centre+side)*gain; lr[1][i]=(centre-side)*gain;
                for(int ch=0;ch<2;++ch) peak[ch]=jmax(peak[ch],std::abs(lr[ch][i]));
                tracePeak=jmax(tracePeak,level*gain);
                if(++tick>=int(rate*.003)){
                    int pos=cursor.load();
                    trace[pos].store(tracePeak);cursor.store((pos+1)%128);
                    tick=0;tracePeak=0;
                }
            }
        }
        bool busy=isNonRealtime();
        if(auto* h=getPlayHead()) if(auto info=h->getPosition()) busy=busy||info->getIsPlaying();
        introSound.mix(b,rate,busy);
        for(int ch=0;ch<2;++ch) peaks[ch].store(jmax(peak[ch],peaks[ch].load()*.94f));
    }
    void getStateInformation(MemoryBlock& dest) override{
        auto state=controls.copyState();
        state.setProperty("introSeen",introShown.load(),nullptr);
        state.setProperty("page",tab.load(),nullptr);
        state.setProperty("width",width.load(),nullptr);
        state.setProperty("colour",colour.load(),nullptr);
        state.setProperty("dark",dark.load(),nullptr);
        state.setProperty("ownColour",String::toHexString((int)ownColour.load()),nullptr);
        MemoryBlock bytes;engine->getStateInformation(bytes);
        state.setProperty("inner",bytes.toBase64Encoding(),nullptr);
        if(auto xml=state.createXml()) copyXmlToBinary(*xml,dest);
    }
    void setStateInformation(const void* data,int n) override{
        if(auto xml=getXmlFromBinary(data,n)){
            auto state=ValueTree::fromXml(*xml);
            if(!state.hasType("Dual")) return;
            introShown=(bool)state.getProperty("introSeen",false);
            tab=jlimit(0,9,(int)state.getProperty("page",0));
            colour=jlimit(0,6,(int)state.getProperty("colour",0));
            if(state.hasProperty("dark")) dark=(bool)state["dark"];
            if(state.hasProperty("ownColour")) ownColour=(unsigned)state["ownColour"].toString().getHexValue32()|0xff000000u;
            width=jlimit(660,1600,(int)state.getProperty("width",1000));
            MemoryBlock bytes;
            if(bytes.fromBase64Encoding(state.getProperty("inner").toString()) && bytes.getSize()>0){
                // Projects saved while the arp was still a separate VST3 have its state in a wrapper.
                if(auto wrapped=getXmlFromBinary(bytes.getData(),(int)bytes.getSize()))
                    if(auto* part=wrapped->getChildByName("IComponent")){
                        MemoryBlock core;
                        if(core.fromBase64Encoding(part->getAllSubText())) bytes=core;
                    }
                engine->setStateInformation(bytes.getData(),(int)bytes.getSize());
            }
            state.removeProperty("inner",nullptr);
            controls.replaceState(state);
        }
    }
    AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override{return true;}
    const String getName() const override{return "ArpShot Fx";}
    bool acceptsMidi() const override{return true;}
    bool producesMidi() const override{return false;}
    double getTailLengthSeconds() const override{return 35.;}
    int getNumPrograms() override{return 1;}
    int getCurrentProgram() override{return 0;}
    void setCurrentProgram(int) override{}
    const String getProgramName(int) override{return {};}
    void changeProgramName(int,const String&) override{}
private:
    // Tell the DAW the project has changed when something inside the arp does.
    void audioProcessorParameterChanged(AudioProcessor*,int,float) override{}
    void audioProcessorParameterChangeGestureEnd(AudioProcessor*,int) override{touched();}
    void audioProcessorChanged(AudioProcessor*,const AudioProcessorListener::ChangeDetails&) override{touched();}
    void touched(){updateHostDisplay(AudioProcessorListener::ChangeDetails().withNonParameterStateChanged(true));}
    std::map<String,Mirror*> mirrors;
    std::array<std::atomic<float>*,12> raw{};
    std::array<SmoothedValue<float>,12> values;
    AudioBuffer<float> wet,delay;
    Reverb reverb;
    double rate=44100.;
    std::array<float,2> low{},high{};
    float lowK=0,highK=0,attack=0,release=0,envelope=0,limiter=1,tracePeak=0;
    int write=0,tick=0;
};
#include "Editor.h"
AudioProcessorEditor* DualFX::createEditor(){return new DualEditor(*this);}
AudioProcessor* JUCE_CALLTYPE createPluginFilter(){return new DualFX();}
