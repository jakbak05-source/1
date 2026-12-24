#include <juce_audio_utils/juce_audio_utils.h>
#include <BinaryData.h>
#include <array>
#include <limits>
using APVTS=juce::AudioProcessorValueTreeState;
using namespace juce;
#include "Effects.h"
#include <set>
// The same source builds the instrument and the effect. In the effect, slot 1 is the track's own audio.
#ifndef ARP_EFFECT
 #define ARP_EFFECT 0
#endif
static constexpr bool isEffect=ARP_EFFECT!=0;
static constexpr int maxSlots=12,maxSteps=16;
// Later additions go on the end so saved projects keep their settings.
static const StringArray rateNames{"1/4","1/8","1/8T","1/16","1/16T","1/32","1/1","1/2.","1/2","1/4.","1/4T","1/8.","1/64"};
static constexpr double stepLengths[]={1.,.5,1./3,.25,1./6,.125,4.,3.,2.,1.5,2./3,.75,.0625};
static const StringArray patternNames{"Up","Down","Up/Down","Random","Crazy","Off","Alt Up","Alt Down","Pop","Pop 2",
    "Chordgate","Stack","Chord Root","As Played","Converge",
    "Glitch","Drunk","Spiral","Fractal","Bounce","Cascade","Strum","Waterfall","Riser","Swarm"};
static const StringArray keyNames{"C","C#","D","D#","E","F","F#","G","G#","A","A#","B"};
static const StringArray scaleNames{"Off","Major","Minor","Harmonic","Dorian","Phrygian","Major 5","Minor 5","Blues","Whole Tone","Japanese"};
static constexpr int scaleBits[]={0xfff,0xab5,0x5ad,0x9ad,0x6ad,0x5ab,0x295,0x4a9,0x4e9,0x555,0x18d};
static const StringArray echoNames{"1/32","1/16","1/8T","1/16.","1/8","1/4T","1/8.","1/4","1/4.","1/2"};
static constexpr float echoBeats[]={.125f,.25f,1.f/3,.375f,.5f,2.f/3,.75f,1.f,1.5f,2.f};
// The knobs on each slot's SOUND view, on the FX page and on the CHAOS page.
struct KnobInfo{const char *id,*label,*unit;float lo,hi,def,centre;};
static const StringArray sourceNames{"LIVE","CATCH","FREEZE"};
static const StringArray chordNames{"MIDI ONLY","SINGLE","OCTAVES","FIFTHS","MAJOR","MINOR","SUS","MINOR 7","MAJOR 9","CLUSTER"};
static const std::vector<int> chordNotes[]={{},{0},{0,12},{0,7,12},{0,4,7},{0,3,7},{0,5,7},{0,3,7,10},{0,4,7,11,14},{0,1,6,11}};
static constexpr KnobInfo inputKnobs[]={{"insrc","SOURCE","",0,2,0,0},{"inchord","CHORD","",0,9,5,0},{"inmix","MIX","%",0,100,100,0},{"ingain","INPUT"," dB",-24,24,0,0},
    {"inthresh","THRESHOLD"," dB",-70,0,-45,0},{"inhold","HOLD"," ms",20,4000,300,500},{"inlen","LENGTH"," ms",50,4000,1000,800},{"inspray","SPRAY"," ms",0,1000,0,200}};
static constexpr KnobInfo soundKnobs[]={{"pan","PAN","",-100,100,0,0},{"fine","FINE"," ct",-100,100,0,0},{"lowcut","LOW CUT"," Hz",20,4000,20,300},
    {"highcut","HIGH CUT"," Hz",150,20000,20000,2500},{"sdrive","DRIVE","%",0,100,0,0},{"splay","PLAYS","%",0,100,100,0},{"late","LATE"," ms",0,250,0,0},{"touch","TOUCH","%",0,100,100,0},
    {"satt","ATTACK"," ms",0,500,0,100},{"srel","RELEASE","%",10,400,100,100},{"spread","SPREAD"," ct",0,100,0,0},{"walk","START RND","%",0,100,0,0}};
static constexpr KnobInfo fxKnobs[]={{"fxcut","CUTOFF"," Hz",30,20000,20000,1200},{"fxres","RESO","%",0,100,0,0},{"fxtype","TYPE","",0,2,0,0},{"fxdrive","DRIVE","%",0,100,0,0},
    {"fxcrush","CRUSH","%",0,100,0,0},{"fxwidth","WIDTH","%",0,200,100,0},{"fxpump","PUMP","%",0,100,0,0},{"dtime","ECHO TIME","",0,9,6,0},{"dfb","ECHO FB","%",0,95,35,0},
    {"dmix","ECHO","%",0,100,0,0},{"vsize","ROOM SIZE","%",0,100,50,0},{"vmix","REVERB","%",0,100,0,0}};
static constexpr KnobInfo chaosKnobs[]={{"camt","AMOUNT","%",0,100,0,0},{"cstut","STUTTER","%",0,100,35,0},{"crev","REVERSE","%",0,100,25,0},{"coct","OCTAVES","%",0,100,30,0},
    {"crat","RATCHET","%",0,100,35,0},{"ctape","TAPE STOP","%",0,100,15,0},{"cdrift","DRIFT","%",0,100,15,0},{"cslice","SLICE","%",0,100,25,0},{"chalf","HALF TIME","%",0,100,12,0},
    {"cpan","PANNER","%",0,100,50,0},{"cscram","SCRAMBLE","%",0,100,30,0},{"cdrop","DROPS","%",0,100,10,0}};
enum Pattern{pUp,pDown,pUpDown,pRandom,pCrazy,pOff,pAltUp,pAltDown,pPop,pPop2,pChordgate,pStack,pRoot,pPlayed,pConverge,
    pGlitch,pDrunk,pSpiral,pFractal,pBounce,pCascade,pStrum,pWaterfall,pRiser,pSwarm};
static String rootId(int slot){return slot==0?String("root"):"root"+String(slot+1);}
static APVTS::ParameterLayout makeLayout()
{
    APVTS::ParameterLayout l;
    auto f=[&](String id,String name,float lo,float hi,float def){
        l.add(std::make_unique<AudioParameterFloat>(ParameterID{id,1},name,NormalisableRange<float>(lo,hi,.01f),def));
    };
    auto choice=[&](String id,String name,StringArray items,int def){
        l.add(std::make_unique<AudioParameterChoice>(ParameterID{id,1},name,items,def));
    };
    choice("rate","Rate",rateNames,3);
    choice("pattern","Pattern",patternNames,0);
    l.add(std::make_unique<AudioParameterInt>(ParameterID{"octaves",1},"Octaves",1,4,1));
    f("gate","Gate",.05f,1,.8f);
    f("swing","Swing",0,.6f,0);
    f("attack","Attack ms",1,200,2);
    f("release","Release ms",5,2000,120);
    for(int i=1;i<=maxSlots;++i){
        String n(i),id=rootId(i-1);
        l.add(std::make_unique<AudioParameterInt>(ParameterID{id,1},"Root "+n,24,96,60,
            AudioParameterIntAttributes().withStringFromValueFunction([](int v,int){return MidiMessage::getMidiNoteName(v,true,true,5);})));
        f("vol"+n,"Vol "+n,0,1.5f,1);
    }
    choice("mode","Mode",{"Layer","Alternate","Random"},0);
    f("glide","Glide ms",0,500,0);
    f("slide","Slide beats",.05f,4,.5f);
    f("gain","Gain",0,1.5f,.8f);
    // Per-slot sample edits. Start and end are proportions of the whole file.
    for(int i=1;i<=maxSlots;++i){
        String n(i);
        auto pos=[&](String id,String name,float def){
            l.add(std::make_unique<AudioParameterFloat>(ParameterID{id,1},name,NormalisableRange<float>(0,1),def));
        };
        pos("start"+n,"Start "+n,0);
        pos("end"+n,"End "+n,1);
        f("fadein"+n,"Fade in ms "+n,0,500,0);
        f("fadeout"+n,"Fade out ms "+n,0,500,0);
        l.add(std::make_unique<AudioParameterBool>(ParameterID{"reverse"+n,1},"Reverse "+n,false));
    }
    auto whole=[&](String id,String name,int lo,int hi,int def){
        l.add(std::make_unique<AudioParameterInt>(ParameterID{id,1},name,lo,hi,def));
    };
    whole("slots","Oneshots",1,maxSlots,isEffect?1:3);
    choice("sync","Arp sync",{"Song","Key"},0);
    l.add(std::make_unique<AudioParameterBool>(ParameterID{"latch",1},"Latch",false));
    whole("steps","Steps",1,maxSteps,maxSteps);
    whole("chance","Chance %",0,100,100);
    whole("human","Humanize %",0,100,0);
    for(int i=1;i<=maxSteps;++i){
        String n(i);
        l.add(std::make_unique<AudioParameterBool>(ParameterID{"son"+n,1},"Step "+n+" on",true));
        whole("svel"+n,"Step "+n+" velocity %",0,100,100);
        whole("snote"+n,"Step "+n+" transpose",-24,24,0);
        whole("shits"+n,"Step "+n+" hits",1,4,1);
    }
    auto knob=[&](const KnobInfo& k,String tail,String prefix){
        const bool list=k.hi-k.lo<12;
        NormalisableRange<float> range(k.lo,k.hi,list||k.hi-k.lo<1000?1.f:0.f);
        if(k.centre>0) range.setSkewForCentre(k.centre);
        l.add(std::make_unique<AudioParameterFloat>(ParameterID{k.id+tail,1},prefix+k.label+(tail.isEmpty()?"":" "+tail),range,k.def));
    };
    for(int i=1;i<=maxSlots;++i) for(auto& k:soundKnobs) knob(k,String(i),"Slot ");
    for(auto& k:fxKnobs) knob(k,"","FX ");
    for(auto& k:chaosKnobs) knob(k,"","Chaos ");
    if(isEffect) for(auto& k:inputKnobs) knob(k,"","Input ");
    for(int i=1;i<=maxSlots;++i) l.add(std::make_unique<AudioParameterBool>(ParameterID{"mute"+String(i),1},"Mute "+String(i),false));
    choice("key","Key",keyNames,0);
    choice("scale","Scale",scaleNames,0);
    whole("transpose","Transpose",-24,24,0);
    l.add(std::make_unique<AudioParameterBool>(ParameterID{"limit",1},"Limiter",false));
    return l;
}
struct Voice {
    double pos=0,inc=1;
    float env=0,vel=0;
    bool active=false,releasing=false;
    int slot=0;
    double mult=1;
    int glideLeft=0;
    double revFrom=0;
    // Edit settings are latched when the note starts.
    double first=0,length=0,fadeIn=0,fadeOut=0;
    bool backwards=false,quick=false,preview=false;
    int key=-1;  // set when the arp is off and a key holds the note
    int wait=0;              // samples before it starts
    double loop=0;           // stutter length in source samples
    float gainL=1,gainR=1,drive=0,attack=0,release=1;
    float lp=0,hp=0;         // filter coefficients, 0 when unused
    float z[2][4]{};
    bool looped=false;
    bool live=false;         // reads the input recorder; first is then an absolute position
};
class ArpProcessor : public AudioProcessor {
public:
    std::atomic<int> finish{0};
    APVTS params{*this,nullptr,"state",makeLayout()};
    static BusesProperties buses(){
        auto b=BusesProperties().withOutput("Out",AudioChannelSet::stereo(),true);
        return isEffect?b.withInput("In",AudioChannelSet::stereo(),true):b;
    }
    ArpProcessor():AudioProcessor(buses()){
        formats.registerBasicFormats();
        auto raw=[&](const String& id){auto* p=params.getRawParameterValue(id);jassert(p!=nullptr);return p;};
        for(int i=0;i<maxSlots;++i){
            String n(i+1);
            slotRaw[i]={raw(rootId(i)),raw("vol"+n),raw("start"+n),raw("end"+n),raw("fadein"+n),raw("fadeout"+n),raw("reverse"+n),raw("mute"+n),{}};
            for(size_t k=0;k<std::size(soundKnobs);++k) slotRaw[i].sound[k]=raw(soundKnobs[k].id+n);
        }
        for(int i=0;i<maxSteps;++i){
            String n(i+1);
            stepRaw[i]={raw("son"+n),raw("svel"+n),raw("snote"+n),raw("shits"+n)};
        }
        for(size_t k=0;k<12;++k){fxRaw[k]=raw(fxKnobs[k].id);chaosRaw[k]=raw(chaosKnobs[k].id);}
        if(isEffect) for(size_t k=0;k<8;++k) inRaw[k]=raw(inputKnobs[k].id);
    }
    // Locked settings are skipped by DICE, RANDOM, presets and resets. Moving them by hand still works.
    bool lockMode=false;
    static String lockName(const String& id){
        for(auto* step:{"son","svel","snote","shits"}) if(id.startsWith(step)) return step;
        return id;
    }
    bool isLocked(const String& id) const{ScopedLock ui(uiLock);return locks.count(lockName(id))>0;}
    void toggleLock(const String& id){
        {
            ScopedLock ui(uiLock);
            const auto name=lockName(id);
            if(!locks.erase(name)) locks.insert(name);
        }
        updateHostDisplay(ChangeDetails().withNonParameterStateChanged(true));
    }
    void clearLocks(){ScopedLock ui(uiLock);locks.clear();}
    size_t lockCount() const{ScopedLock ui(uiLock);return locks.size();}
    static bool liveSlot(int slot){return isEffect&&slot==0;}
    bool load(int slot,const File& file,bool resetEdits=false){
        if(liveSlot(slot)) return false;
        std::unique_ptr<AudioFormatReader> r(formats.createReaderFor(file));
        if(!r || r->lengthInSamples<2 || r->numChannels==0 || r->sampleRate<=0) return false;
        const int len=(int)jmin<juce::int64>(r->lengthInSamples,(juce::int64)(r->sampleRate*30));
        AudioBuffer<float> next((int)jmin(2u,r->numChannels),len);
        if(!r->read(&next,0,len,0,true,true)) return false;
        std::vector<float> p(300);
        for(int i=0;i<300;++i){
            int a=(int)((juce::int64)i*len/300);
            p[(size_t)i]=next.getMagnitude(a,jmin(jmax(1,len/300),len-a));
        }
        if(resetEdits) resetEdit(slot);
        ScopedLock ui(uiLock);
        {
            SpinLock::ScopedLockType sl(lock);
            std::swap(sample[slot],next);
            fileRate[slot]=r->sampleRate;
            for(auto& v:voices) if(v.slot==slot) v.active=false;
            previewPos=-1.f;
        }
        peaks[slot]=std::move(p);
        path[slot]=file.getFullPathName();
        missing[slot]=false;
        ++revision;
        return true;
    }
    void loadOrRemember(int slot,const String& file){
        if(File::isAbsolutePath(file) && !load(slot,File(file))){
            // Keep the reference so saving again doesn't lose it.
            ScopedLock ui(uiLock);
            path[slot]=file;
            missing[slot]=true;
            ++revision;
        }
    }
    // ---- presets: every setting plus where the samples are. The theme and window stay as they are.
    static File presetFolder(){
        auto base=File::getSpecialLocation(File::userApplicationDataDirectory);
       #if JUCE_MAC
        base=base.getChildFile("Application Support");
       #endif
        return base.getChildFile("Pilgrim").getChildFile("Oneshot Arp PSP").getChildFile(isEffect?"Effect Presets":"Presets");
    }
    static StringArray presetNames(){
        StringArray names;
        for(auto& f:presetFolder().findChildFiles(File::findFiles,false,"*.arp")) names.add(f.getFileNameWithoutExtension());
        names.sortNatural();
        return names;
    }
    // ArpShot Fx adds its Master and FX pages to every preset through these.
    std::function<void(XmlElement&)> alsoCapture;
    std::function<void(const XmlElement*)> alsoApply;
    std::unique_ptr<XmlElement> capture(){
        auto xml=std::make_unique<XmlElement>("ARPPRESET");
        if(alsoCapture) alsoCapture(*xml);
        for(auto* q:getParameters())
            if(auto* p=dynamic_cast<RangedAudioParameter*>(q)) xml->setAttribute(p->getParameterID(),String(p->convertFrom0to1(p->getValue()),5));
        ScopedLock ui(uiLock);
        for(int i=0;i<maxSlots;++i) if(path[i].isNotEmpty()) xml->setAttribute("file"+String(i),path[i]);
        return xml;
    }
    // Without a preset this is INIT: everything at its default and no samples. Locked settings stay put.
    void apply(const XmlElement* xml){
        previewRequest=-2;
        for(auto* q:getParameters())
            if(auto* p=dynamic_cast<RangedAudioParameter*>(q)){
                const auto id=p->getParameterID();
                if(isLocked(id)) continue;
                const float to=xml!=nullptr&&xml->hasAttribute(id)?p->convertTo0to1((float)xml->getDoubleAttribute(id)):p->getDefaultValue();
                if(std::abs(to-p->getValue())<1.0e-6f) continue;
                p->beginChangeGesture();
                p->setValueNotifyingHost(to);
                p->endChangeGesture();
            }
        for(int i=0;i<maxSlots;++i){
            if(liveSlot(i)) continue;
            const String file=xml!=nullptr?xml->getStringAttribute("file"+String(i)):String();
            {ScopedLock ui(uiLock);if(file==path[i]&&!missing[i]) continue;}
            if(file.isEmpty()) clearSlot(i); else loadOrRemember(i,file);
        }
        if(alsoApply) alsoApply(xml);
        loadedAs=capture()->toString();
        updateHostDisplay(ChangeDetails().withNonParameterStateChanged(true));
    }
    bool changedSinceLoad(){return capture()->toString()!=loadedAs;}
    String presetName{"INIT"},loadedAs;
    std::unique_ptr<XmlElement> unsaved;   // work that was on screen before stepping to another preset
    void resetEdit(int slot){
        for(auto* id:{"start","end","fadein","fadeout","reverse"}) if(!isLocked(id+String(slot+1))) restore(id+String(slot+1));
    }
    void resetSound(int slot){for(auto& k:soundKnobs) if(!isLocked(k.id+String(slot+1))) restore(k.id+String(slot+1));}
    void restore(const String& id){
        if(auto* p=params.getParameter(id)){
            p->beginChangeGesture();
            p->setValueNotifyingHost(p->getDefaultValue());
            p->endChangeGesture();
        }
    }
    double seconds(int slot){
        if(liveSlot(slot)) return 1;
        ScopedLock ui(uiLock);
        return sample[slot].getNumSamples()/fileRate[slot];
    }
    // Loudest value in each column of a stretch of the sample, for the edit view.
    void getColumns(int slot,double from,double to,std::vector<float>& cols){
        ScopedLock ui(uiLock);
        const int n=sample[slot].getNumSamples();
        for(size_t i=0;i<cols.size();++i){
            if(n<2){cols[i]=0;continue;}
            int a=jlimit(0,n-1,(int)((from+(to-from)*(double)i/(double)cols.size())*n));
            int b=jlimit(a+1,n,(int)((from+(to-from)*(double)(i+1)/(double)cols.size())*n));
            cols[i]=sample[slot].getMagnitude(a,b-a);
        }
    }
    std::atomic<int> previewRequest{-1};  // slot to audition, -2 stops it
    std::atomic<float> previewPos{-1.f};  // proportion of the file, -1 when idle
    std::atomic<int> revision{0},editorWidth{1300};
    std::atomic<bool> running{false};
    std::atomic<int> uiStep{-1};
    std::atomic<float> meter[2]{{0.f},{0.f}};
    int slotCount() const{return (int)params.getRawParameterValue("slots")->load();}
    std::atomic<float> brightness{1.f};
    void clearSlot(int slot){
        AudioBuffer<float> old;
        ScopedLock ui(uiLock);
        {
            SpinLock::ScopedLockType sl(lock);
            std::swap(sample[slot],old);
            for(auto& v:voices) if(v.slot==slot) v.active=false;
            previewPos=-1.f;
        }
        missing[slot]=false;
        ++revision;
        peaks[slot].clear();
        path[slot].clear();
    }
    bool isMissing(int slot){ScopedLock ui(uiLock);return missing[slot];}
    void getDisplay(int slot,std::vector<float>& p,String& name){
        if(liveSlot(slot)){
            // The last three seconds of input, newest on the right.
            p.resize(300);
            const int now=scopeAt.load();
            for(int i=0;i<300;++i) p[(size_t)i]=scope[(size_t)((now+i)%300)].load();
            name="LIVE INPUT";
            return;
        }
        ScopedLock ui(uiLock);
        p=peaks[slot];
        name=path[slot].isEmpty()?String():File(path[slot]).getFileName();
    }
    void prepareToPlay(double sr,int block) override {
        rate=sr;
        effects.prepare(sr,block);
        if(isEffect){
            tape.setSize(2,nextPowerOfTwo((int)(sr*10)));
            tape.clear();
            dry.setSize(2,jmax(16,block));
            head=0; onset=-1; quietFor=1e9; env=slow=0; autoRoot=-1; autoChord=0; scopePeak=0; scopeCount=0;
            smoothMix.reset(sr,.03);
            smoothMix.setCurrentAndTargetValue(inRaw[2]->load()*.01f);
        }
        held.fill(0);
        pedalled.fill(false);
        down.fill(false);
        sustain=wasRunning=wasLatched=false;
        lastStep=std::numeric_limits<juce::int64>::min();
        smoothGain.reset(sr,.02);
        smoothGain.setCurrentAndTargetValue(params.getRawParameterValue("gain")->load());
        for(int i=0;i<maxSlots;++i){
            smoothVol[i].reset(sr,.02);
            smoothVol[i].setCurrentAndTargetValue(slotRaw[i].vol->load());
        }
        for(auto& v:voices) v.active=false;
    }
    void releaseResources() override {}
    bool isBusesLayoutSupported(const BusesLayout& l) const override{
        auto out=l.getMainOutputChannelSet();
        if(isEffect&&l.getMainInputChannelSet()!=out) return false;
        return out==AudioChannelSet::stereo()||out==AudioChannelSet::mono();
    }
    void processBlock(AudioBuffer<float>& out,MidiBuffer& midi) override {
        ScopedNoDenormals noDenormals;
        if(isEffect){
            // Hosts may send more than they promised, so work in pieces that fit.
            const int most=dry.getNumSamples();
            if(out.getNumSamples()>most&&most>0){
                for(int at=0;at<out.getNumSamples();at+=most){
                    const int n=jmin(most,out.getNumSamples()-at);
                    AudioBuffer<float> part(out.getArrayOfWritePointers(),out.getNumChannels(),at,n);
                    MidiBuffer some;
                    some.addEvents(midi,at,n,-at);
                    pieceAt=at;
                    processBlock(part,some);
                }
                pieceAt=0;
                return;
            }
            record(out);
        }
        out.clear();
        auto get=[&](const char* id){return params.getRawParameterValue(id)->load();};
        const double len=stepLengths[(int)get("rate")],delay=len*get("swing"),gate=get("gate");
        const int pattern=(int)get("pattern"),octs=(int)get("octaves"),mode=(int)get("mode"),steps=(int)get("steps");
        const bool off=pattern==pOff,keySync=get("sync")>.5f,latch=get("latch")>.5f;
        const float chance=get("chance")*.01f,human=get("human")*.01f;
        const int glide=(int)(get("glide")*.001*rate);
        slots=(int)get("slots");
        const float att=(float)(1./(get("attack")*.001*rate)),rel=(float)(1./(get("release")*.001*rate)),
            quickRel=jmax(rel,(float)(1./(.004*rate)));
        smoothGain.setTargetValue(get("gain"));
        for(int i=0;i<maxSlots;++i){
            const auto& p=slotRaw[i];
            smoothVol[i].setTargetValue(p.vol->load());
            edits[i]={p.start->load(),p.end->load(),p.fadeIn->load(),p.fadeOut->load(),p.reverse->load()>.5f,p.mute->load()>.5f,{}};
            for(size_t k=0;k<std::size(soundKnobs);++k) edits[i].sound[k]=p.sound[k]->load();
        }
        for(size_t k=0;k<12;++k) chaos[k]=chaosRaw[k]->load()*.01f;
        key=(int)get("key"); scale=scaleBits[(int)get("scale")]; transpose=(int)get("transpose");
        double bpm=120;
        bool playing=false;
        if(auto* head=getPlayHead())
            if(auto info=head->getPosition()){
                bpm=info->getBpm().orFallback(120.);
                if(bpm<1) bpm=120;
                // Key sync runs its own clock from the first key instead of the song's.
                if(!keySync&&info->getIsPlaying()) if(auto ppq=info->getPpqPosition()){pos=*ppq+pieceAt*bpm/60./rate;playing=true;}
            }
        const double perSample=bpm/60./rate,blockPos=pos;
        sinceBlock=out.getNumSamples();
        SpinLock::ScopedTryLockType sl(lock);
        bool ready=false;
        if(sl.isLocked()) for(auto& smp:sample) ready=ready||smp.getNumSamples()>1;
        if(sl.isLocked()&&isEffect) ready=true;
        if(ready) handlePreview();
        if(wasLatched&&!latch) for(size_t k=0;k<128;++k) if(!down[k]&&!pedalled[k]) held[k]=0;
        wasLatched=latch;
        auto press=[&](int note,float vel){
            const auto k=(size_t)note;
            // With latch on, a fresh chord replaces the one still ringing.
            if(latch&&std::none_of(down.begin(),down.end(),[](bool d){return d;})){held.fill(0);pedalled.fill(false);}
            if(!anyHeld()){
                count=0; lastNote=-1; bend=0; bendLeft=0; nowCount=0; hit=0; hits=1;
                lastStep=std::numeric_limits<juce::int64>::min();
                if(!playing) pos=0;
                else{
                    // A note a hair early belongs to the next step. Without this
                    // it fires twice and the pattern starts on its second note.
                    const double p0=std::floor(pos/(2*len))*2*len;
                    const bool second=pos-p0>=len+delay;
                    const double next=second?p0+2*len:p0+len+delay;
                    if(next-pos<jmin(.012*rate*perSample,len*.1))
                        lastStep=(juce::int64)std::floor(pos/(2*len))*2+(second?1:0);
                }
            }
            held[k]=vel; down[k]=true; pedalled[k]=false; stamp[k]=++stamps;
            if(off&&ready){
                now[0]={note,vel};
                nowCount=1;
                nowReverse=false;
                spice=Spice();
                shape=0;
                stepSamples=.25/perSample;
                rollSpice();
                pickSlot(mode);
                ++count;
                fire(mode,glide,note);
                nowCount=0;
            }
        };
        auto lift=[&](int note){
            const auto k=(size_t)note;
            down[k]=false;
            if(latch) return;
            if(sustain) pedalled[k]=held[k]>0; else held[k]=0;
        };
        if(isEffect){
            // With no MIDI held, the arp plays its own chord while the input is above the threshold.
            const int chord=(int)inRaw[1]->load(),root=jlimit(0,110,(int)slotRaw[0].root->load());
            const bool open=quietFor<inRaw[5]->load()*.001*rate||(int)inRaw[0]->load()==2;
            const bool mine=autoRoot>=0;
            const bool wanted=chord>0&&open&&(mine||!anyHeld());
            if(mine&&(!wanted||chord!=autoChord||root!=autoRoot)) dropAuto();
            if(wanted&&autoRoot<0){
                autoRoot=root; autoChord=chord;
                for(int n:chordNotes[chord]) press(root+n,.9f);
            }
        }
        // START on the console holds a minor chord on slot 1's root.
        if(const bool want=running.load();want!=wasRunning){
            wasRunning=want;
            if(isEffect&&want) dropAuto();
            if(want) chordRoot=jmin((int)slotRaw[0].root->load(),120);
            for(int step:{0,3,7}){
                const int k=chordRoot+step;
                if(want) press(k,.8f); else{held[(size_t)k]=0;down[(size_t)k]=false;}
            }
        }
        auto it=midi.cbegin();
        for(int i=0;i<out.getNumSamples();++i,pos+=perSample){
            sinceBlock=out.getNumSamples()-i;
            for(;it!=midi.cend() && (*it).samplePosition<=i;++it){
                auto m=(*it).getMessage();
                if(m.isNoteOnOrOff() && m.getChannel()!=1){
                    if(m.isNoteOn()) for(int k=0;k<128;++k) if(held[k]>0){
                        bendLeft=jmax(1,(int)(get("slide")/perSample));
                        bendStep=(m.getNoteNumber()-k-bend)/bendLeft;
                        break;
                    }
                } else if(m.isNoteOn()){
                    if(isEffect) dropAuto();
                    press(m.getNoteNumber(),m.getFloatVelocity());
                }
                else if(m.isNoteOff()) lift(m.getNoteNumber());
                else if(m.isSustainPedalOn()) sustain=true;
                else if(m.isSustainPedalOff()){
                    sustain=false;
                    for(size_t k=0;k<128;++k) if(pedalled[k]){held[k]=0;pedalled[k]=false;}
                } else if(m.isAllNotesOff()||m.isAllSoundOff()){held.fill(0);pedalled.fill(false);down.fill(false);}
            }
            const double pair=std::floor(pos/(2*len)),pairStart=pair*2*len;
            const bool odd=pos-pairStart>=len+delay;
            const auto step=(juce::int64)pair*2+(odd?1:0);
            const double start=pairStart+(odd?len+delay:0.),dur=odd?len-delay:len+delay;
            const bool any=anyHeld();
            if(step!=lastStep && any && ready && !off){
                lastStep=step;
                stutter=false;
                const int s=(int)(((step%steps)+steps)%steps);
                const auto& st=stepRaw[s];
                uiStep=s;
                hits=(int)st.hits->load();
                hit=jlimit(0,hits-1,(int)((pos-start)/(dur/hits)));
                stepSamples=dur/hits*gate/perSample;
                releaseArp();
                nowCount=0;
                // A switched-off step is a rest and doesn't use up a note of the pattern.
                spice=Spice();
                shape=0;
                if(st.on->load()>.5f){
                    choose(pattern,octs);
                    rollSpice();
                    pickSlot(mode);
                    ++count;
                    if(random.nextFloat()>=chance) nowCount=0;
                    for(int n=0;n<nowCount;++n){
                        now[(size_t)n].note+=(int)st.note->load();
                        now[(size_t)n].vel*=st.vel->load()*.01f*(1.f-human*.7f*random.nextFloat());
                    }
                    hit=jlimit(0,hits-1,(int)((pos-start)/(dur/hits)));
                    stepSamples=dur/hits*gate/perSample;
                    fire(mode,glide,-1);
                }
            }
            const double sub=dur/hits;
            if(step==lastStep && any && ready && !off){
                const int h=jmin(hits-1,(int)((pos-start)/sub));
                if(h>hit){hit=h;releaseArp();fire(mode,0,-1);}
                if(stutter && pos>=start+hit*sub+sub*gate*.5){stutter=false;restart();}
            }
            const bool closed=pos-start-hit*sub>=sub*gate||!any;
            if(bendLeft>0){bend+=bendStep;--bendLeft;}
            const double ratio=std::pow(2.,bend/12.);
            const float gain=smoothGain.getNextValue();
            float level[maxSlots];
            for(int k=0;k<maxSlots;++k) level[k]=smoothVol[k].getNextValue()*gain;
            if(!ready) continue;
            for(auto& v:voices){
                if(!v.active) continue;
                if(v.wait>0){
                    if(v.key>=0?held[(size_t)v.key]<=0:(!any&&!v.preview)) v.active=false;
                    --v.wait;
                    continue;
                }
                const auto& smp=v.live?tape:sample[v.slot];
                const int n=smp.getNumSamples();
                if(v.key>=0?held[(size_t)v.key]<=0:closed&&!v.preview) v.releasing=true;
                v.env=v.releasing?v.env-(v.quick?quickRel:rel*v.release):jmin(1.f,v.env+(v.attack>0?v.attack:att));
                const double end=v.revFrom>0?jmin(v.revFrom,v.length-2):v.length-1;
                if(v.env<=0 || v.pos>=end){v.active=false;if(v.preview) previewPos=-1.f;continue;}
                double read=v.revFrom>0?end-v.pos:v.pos;
                if(v.backwards) read=v.length-1-read;
                read+=v.first;
                // Live notes can never read past what has been played so far.
                if(v.live) read=jlimit(jmax(0.,(double)head-n+8),jmax(0.,(double)(frozen?head:head-out.getNumSamples()+i)-3),read);
                const auto whole=(juce::int64)read;
                const int a=v.live?(int)(whole&(n-1)):jlimit(0,n-2,(int)read);
                const float t=v.live?(float)(read-(double)whole):(float)(read-a);
                const int i0=v.live?(a-1)&(n-1):jmax(0,a-1),i2=v.live?(a+1)&(n-1):a+1,i3=v.live?(a+2)&(n-1):jmin(n-1,a+2);
                float amp=v.env*v.vel*level[v.slot]*jmin(1.f,(float)((end-v.pos)/jmax(64.,v.fadeOut)));
                if(v.fadeIn>0) amp*=jmin(1.f,(float)(v.pos/v.fadeIn));
                if(v.loop>0) amp*=(float)jlimit(0.,1.,jmin(v.pos,v.loop-v.pos)/24.+(v.pos<24&&!v.looped?1.:0.));
                for(int ch=0;ch<out.getNumChannels();++ch){
                    auto* d=smp.getReadPointer(jmin(ch,smp.getNumChannels()-1));
                    // Four-point cubic keeps repitched samples brighter than linear.
                    const float y0=d[i0],y1=d[a],y2=d[i2],y3=d[i3];
                    const float c1=.5f*(y2-y0),c2=y0-2.5f*y1+2*y2-.5f*y3,c3=.5f*(y3-y0)+1.5f*(y1-y2);
                    float y=((c3*t+c2)*t+c1)*t+y1;
                    if(ch<2){
                        auto& z=v.z[ch];
                        if(v.drive>0) y=std::tanh(y*(1+v.drive*v.drive*24))*(1.f/std::pow(1+v.drive*v.drive*24,.5f));
                        if(v.lp>0){z[0]+=(y-z[0])*v.lp;z[1]+=(z[0]-z[1])*v.lp;y=z[1];}
                        if(v.hp>0){z[2]+=(y-z[2])*v.hp;y-=z[2];z[3]+=(y-z[3])*v.hp;y-=z[3];}
                    }
                    out.addSample(ch,i,y*amp*(out.getNumChannels()<2?1.f:ch==0?v.gainL:v.gainR));
                }
                if(v.preview) previewPos=(float)(read/n);
                v.pos+=v.preview?v.inc:v.inc*ratio;
                if(v.loop>0&&v.pos>=v.loop){v.pos-=v.loop;v.looped=true;}
                if(v.glideLeft>0){v.inc*=v.mult;--v.glideLeft;}
            }
        }
        if(off||!anyHeld()) uiStep=-1;
        Effects::Settings fx;
        fx.cutoff=fxRaw[0]->load(); fx.res=fxRaw[1]->load()*.01f; fx.type=(int)fxRaw[2]->load(); fx.drive=fxRaw[3]->load()*.01f;
        fx.crush=fxRaw[4]->load()*.01f; fx.width=fxRaw[5]->load()*.01f; fx.pump=fxRaw[6]->load()*.01f;
        fx.delayBeats=echoBeats[(int)fxRaw[7]->load()]; fx.feedback=fxRaw[8]->load()*.01f; fx.delayMix=fxRaw[9]->load()*.01f;
        fx.size=fxRaw[10]->load()*.01f; fx.verbMix=fxRaw[11]->load()*.01f;
        fx.limit=get("limit")>.5f;
        effects.process(out,fx,blockPos,perSample);
        if(isEffect){
            smoothMix.setTargetValue(inRaw[2]->load()*.01f);
            for(int i=0;i<out.getNumSamples();++i){
                const float mix=smoothMix.getNextValue();
                for(int c=0;c<jmin(2,out.getNumChannels());++c) out.setSample(c,i,out.getSample(c,i)*mix+dry.getSample(c,i)*(1-mix));
            }
        }
        for(int c=0;c<2;++c) meter[c]=jmax(meter[c].load(),out.getMagnitude(jmin(c,out.getNumChannels()-1),0,out.getNumSamples()));
    }
    AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override{return true;}
    const String getName() const override{return isEffect?"ArpShot Fx":"ArpShot";}
    bool acceptsMidi() const override{return true;}
    bool producesMidi() const override{return false;}
    double getTailLengthSeconds() const override{return 8.;}
    int getNumPrograms() override{return 1;}
    int getCurrentProgram() override{return 0;}
    void setCurrentProgram(int) override{}
    const String getProgramName(int) override{return {};}
    void changeProgramName(int,const String&) override{}
    void getStateInformation(MemoryBlock& dest) override{
        auto state=params.copyState();
        state.setProperty("pspFinish",finish.load(),nullptr);
        state.setProperty("editorWidth",editorWidth.load(),nullptr);
        state.setProperty("brightness",brightness.load(),nullptr);
        state.setProperty("presetName",presetName,nullptr);
        {
            ScopedLock ui(uiLock);
            StringArray names;
            for(auto& l:locks) names.add(l);
            state.setProperty("locks",names.joinIntoString(" "),nullptr);
            for(int i=0;i<maxSlots;++i) state.setProperty("file"+String(i),path[i],nullptr);
        }
        if(auto xml=state.createXml()) copyXmlToBinary(*xml,dest);
    }
    void setStateInformation(const void* data,int size) override{
        if(auto xml=getXmlFromBinary(data,size)){
            auto state=ValueTree::fromXml(*xml);
            params.replaceState(state);
            finish.store(jlimit(0,7,(int)state.getProperty("pspFinish",0)));
            editorWidth.store(jlimit(780,2080,(int)state.getProperty("editorWidth",1300)));
            {
                ScopedLock ui(uiLock);
                locks.clear();
                for(auto& l:StringArray::fromTokens(state.getProperty("locks").toString()," ","")) if(l.isNotEmpty()) locks.insert(l);
            }
            presetName=state.getProperty("presetName","INIT").toString();
            loadedAs.clear();
            brightness.store(jlimit(.4f,1.f,(float)state.getProperty("brightness",1.f)));
            for(int i=0;i<maxSlots;++i){
                if(liveSlot(i)) continue;
                clearSlot(i);
                auto p=state.getProperty("file"+String(i)).toString();
                if(i==0&&p.isEmpty()) p=state.getProperty("file").toString();
                loadOrRemember(i,p);
            }
        }
    }
private:
    struct Edit{float start=0,end=1,fadeIn=0,fadeOut=0;bool reverse=false,mute=false;float sound[12]{};};
    enum Sound{sPan,sFine,sLow,sHigh,sDrive,sPlays,sLate,sTouch,sAttack,sRelease,sSpread,sWalk};
    enum Chaos{cAmount,cStutter,cReverse,cOctaves,cRatchet,cTape,cDrift,cSlice,cHalf,cPanner,cScramble,cDrops};
    // What the chaos engine decided for the current step.
    struct Spice{bool stutter=false,tape=false,slice=false,half=false;float where=0,drift=0,pan=0,length=0;};
    struct SlotRaw{std::atomic<float> *root,*vol,*start,*end,*fadeIn,*fadeOut,*reverse,*mute;std::array<std::atomic<float>*,12> sound;};
    struct StepRaw{std::atomic<float> *on,*vel,*note,*hits;};
    struct Note{int note;float vel;};
    friend struct ArpTest;
    void releaseArp(){for(auto& v:voices) if(!v.preview&&v.key<0) v.releasing=true;}
    void dropAuto(){
        if(autoRoot<0) return;
        for(int n:chordNotes[autoChord]){held[(size_t)(autoRoot+n)]=0;down[(size_t)(autoRoot+n)]=false;}
        autoRoot=-1;
    }
    // Keeps ten seconds of input and spots each new hit in it.
    void record(const AudioBuffer<float>& in){
        const int n=in.getNumSamples(),mask=tape.getNumSamples()-1,channels=in.getNumChannels();
        const float gain=Decibels::decibelsToGain(inRaw[3]->load()),floor=Decibels::decibelsToGain(inRaw[4]->load());
        const bool freeze=(int)inRaw[0]->load()==2;
        if(freeze&&!frozen) frozeQuiet=quietFor>.1*rate;
        frozen=freeze;
        const float fall=(float)std::exp(-1./(.05*rate)),creep=(float)(1.-std::exp(-1./(.12*rate)));
        const int every=jmax(1,(int)(rate*.01));
        for(int i=0;i<n;++i){
            float top=0;
            for(int c=0;c<2;++c){
                const float x=channels>0?in.getSample(jmin(c,channels-1),i):0.f;
                dry.setSample(c,i,x);
                top=jmax(top,std::abs(x*gain));
                if(!frozen) tape.setSample(c,(int)(head&mask),x*gain);
            }
            env=jmax(top,env*fall);
            slow+=(env-slow)*creep;
            if(env>floor){
                if((quietFor>.03*rate||env>slow*2.2f)&&head-onset>(juce::int64)(.07*rate)&&!frozen) onset=head-(juce::int64)jmin((double)head,.002*rate);
                quietFor=0;
            }else quietFor+=1;
            if(!frozen) ++head;
            scopePeak=jmax(scopePeak,top);
            if(++scopeCount>=every){
                const int at=scopeAt.load();
                scope[(size_t)at]=scopePeak;
                scopeAt=(at+1)%300;
                scopePeak=0; scopeCount=0;
            }
        }
    }
    // Decides which stretch of the input a live note plays, now that its speed is known.
    void aim(Voice& v,double fromBlockEnd){
        const double now=(double)head-(frozen?0:fromBlockEnd)-4,longest=v.length;
        const bool behind=v.backwards||v.revFrom>0;
        double from;
        if(frozen){
            // Hold what is sounding right now, or the last hit if the track had already gone quiet.
            const bool recent=(double)onset>now-longest*2;
            from=onset>=0&&(recent||frozeQuiet)?(double)onset:now-longest;
        }
        else if((int)inRaw[0]->load()==1&&onset>=0) from=(double)onset;
        else if(behind) from=now-(v.revFrom>0?jmin(v.revFrom,longest):longest);
        // Higher notes read faster than real time, so they start far enough back to last the step.
        else from=now-jmin(longest,jmax(0.,(v.inc-1)*(stepSamples+.05*rate)));
        from-=random.nextDouble()*inRaw[7]->load()*.001*rate;
        v.first=jmax(0.,from);
    }
    Voice* freeVoice(){
        Voice* target=&voices[0];
        for(auto& v:voices){
            if(!v.active) return &v;
            if(v.env<target->env) target=&v;
        }
        return target;
    }
    static void setPan(Voice& v,float pan){
        pan=jlimit(-1.f,1.f,pan);
        v.gainL=pan>0?std::cos(pan*MathConstants<float>::halfPi):1.f;
        v.gainR=pan<0?std::cos(pan*MathConstants<float>::halfPi):1.f;
    }
    void begin(Voice& v,int slot,double inc,float vel,bool forPreview=false){
        v=Voice();
        v.inc=inc; v.vel=vel; v.active=true; v.slot=slot;
        const auto& e=edits[slot];
        v.live=liveSlot(slot);
        const double n=v.live?jmax(256.,inRaw[6]->load()*.001*rate):(double)sample[slot].getNumSamples();
        const double shortest=jmin(n,128.);
        v.first=v.live?0.:jlimit(0.,n-shortest,(double)jmin(e.start,e.end)*n);
        v.length=v.live?n:jlimit(shortest,n-v.first,(double)jmax(e.start,e.end)*n-v.first);
        v.fadeIn=jmin(v.length,e.fadeIn*.001*fileRate[slot]);
        v.fadeOut=jmin(v.length,e.fadeOut*.001*fileRate[slot]);
        v.backwards=e.reverse;
        const float* s=e.sound;
        if(s[sWalk]>0&&!forPreview){
            const double skip=random.nextDouble()*s[sWalk]*.009*(v.length-shortest);
            v.length-=skip;
            if(!e.reverse) v.first+=skip;
        }
        const float tune=s[sFine]+(random.nextFloat()*2-1)*s[sSpread];
        if(tune!=0) v.inc*=std::pow(2.,tune/1200.);
        v.vel=1.f-(1.f-vel)*s[sTouch]*.01f;
        setPan(v,s[sPan]*.01f);
        v.drive=s[sDrive]*.01f;
        v.lp=s[sHigh]<19900?(float)(1.-std::exp(-MathConstants<double>::twoPi*jmin((double)s[sHigh]*1.55,rate*.49)/rate)):0.f;
        v.hp=s[sLow]>20.5f?(float)(1.-std::exp(-MathConstants<double>::twoPi*s[sLow]*.65/rate)):0.f;
        v.attack=s[sAttack]>0?(float)(1./(s[sAttack]*.001*rate)):0.f;
        v.release=100.f/s[sRelease];
        v.wait=forPreview?0:(int)(s[sLate]*.001*rate);
    }
    // Crazy mode's stutter: fade the old voice out quickly instead of cutting it dead.
    void restart(){
        std::array<Voice,8> again;
        size_t n=0;
        for(auto& v:voices) if(v.active&&!v.releasing&&!v.preview&&v.wait==0&&n<again.size()){
            again[n]=v;
            again[n].pos=0;
            again[n++].env=0;
            v.releasing=v.quick=true;
        }
        for(size_t i=0;i<n;++i) *freeVoice()=again[i];
    }
    void handlePreview(){
        const int want=previewRequest.exchange(-1);
        if(want==-1) return;
        for(auto& v:voices) if(v.preview&&v.active){v.preview=false;v.releasing=v.quick=true;}
        previewPos=-1.f;
        if(want>=0&&!liveSlot(want)&&sample[want].getNumSamples()>1){
            auto* v=freeVoice();
            begin(*v,want,fileRate[want]/rate,1.f,true);
            v->preview=true;
        }
    }
    bool anyHeld() const{
        for(float v:held) if(v>0) return true;
        return false;
    }
    // Fills now[] with what this step plays, before the step row is applied.
    void choose(int pattern,int octs){
        nowCount=0;
        nowReverse=false;
        std::array<int,128> base;
        int m=0;
        for(int k=0;k<128;++k) if(held[(size_t)k]>0) base[(size_t)m++]=k;
        if(!m) return;
        if(pattern==pPlayed)
            std::sort(base.begin(),base.begin()+m,[this](int a,int b){return stamp[(size_t)a]<stamp[(size_t)b];});
        const int n=m*octs;
        auto add=[&](int i,int up){
            const int k=base[(size_t)(i%m)];
            now[(size_t)nowCount++]={k+12*(i/m)+up,held[(size_t)k]};
        };
        const int alt=n>1?count%(2*(n-1)):0,c=count%n;
        switch(pattern){
            case pDown: add(n-1-c,0); break;
            case pUpDown: {int i=n>1?count%(2*n-2):0; if(i>=n) i=2*n-2-i; add(i,0); break;}
            case pRandom: add(random.nextInt(n),0); break;
            case pCrazy:
                add(random.nextInt(n),0);
                if(random.nextFloat()<.1f){nowCount=0;return;}
                if(random.nextFloat()<.45f){
                    const int jumps[]={-12,12,24};
                    now[0].note+=jumps[random.nextInt(3)];
                }
                stutter=random.nextFloat()<.25f;
                nowReverse=random.nextFloat()<.2f;
                break;
            case pAltUp: add(alt%2==0?0:1+alt/2,0); break;           // lowest note between each
            case pAltDown: add(alt%2==0?n-1:n-2-alt/2,0); break;     // highest note between each
            case pPop: add((count/2)%n,12*(count%2)); break;
            case pPop2: add((count/3)%n,12*(count%3)); break;
            case pChordgate: for(int i=0;i<m;++i) add((count%octs)*m+i,0); break;
            case pStack: for(int i=0;i<=count%m;++i) add(((count/m)%octs)*m+i,0); break;
            case pRoot: add((count%octs)*m,0); break;
            case pGlitch: {
                add(random.nextInt(n),0);
                const int split[]={1,1,2,3,4,6,8},jumps[]={0,0,0,12,-12,7,24};
                hits=jmax(hits,split[random.nextInt(7)]);
                now[0].note+=jumps[random.nextInt(7)];
                nowReverse=random.nextFloat()<.3f;
                spice.stutter=random.nextFloat()<.25f;
                spice.length=random.nextFloat();
                spice.pan=random.nextFloat()*1.6f-.8f;
                break;
            }
            case pDrunk: walk=count==0?0:jlimit(0,2*n-1,walk+random.nextInt(3)-1+(random.nextInt(6)==0?2:0)); add(walk%n,12*(walk/n)); break;
            case pSpiral: {const int turn=(count/n)%6; add(c,12*(turn<4?turn:6-turn)); break;}
            case pFractal: {
                // Self-similar order from the binary digits of the step number.
                int ones=0,twos=0;
                for(int q=count,k=0;q>0;q>>=1,++k) if(q&1){++ones;if(k%2) ++twos;}
                add(ones%n,12*(twos%3));
                break;
            }
            case pBounce: {const int drop[]={1,1,2,2,3,4,6,8}; hits=jmax(hits,drop[count%8]); add((count/8)%n,0); break;}
            case pCascade: for(int i=0;i<m;++i) add((count%octs)*m+i,0); hits=jmax(hits,jmin(8,m)); shape=1; break;
            case pStrum: for(int i=0;i<m;++i) add((count%octs)*m+(count%2?m-1-i:i),0); shape=2; break;
            case pWaterfall: add(c,24); hits=jmax(hits,4); shape=3; break;
            case pRiser: add((count/12)%n,count%12); break;
            case pSwarm: add(c,0); add(c,0); add(c,12); add(c,-12); shape=4; break;
            case pConverge: add(c%2==0?c/2:n-1-c/2,0); break;
            default: add(c,0); break;
        }
    }
    // Rolls the CHAOS page's dice for this step.
    void rollSpice(){
        const float amount=chaos[cAmount];
        if(amount<=0||!nowCount) return;
        auto roll=[&](Chaos c){return random.nextFloat()<amount*chaos[c];};
        if(roll(cDrops)){nowCount=0;return;}
        if(roll(cScramble)){
            int list[128],m=0;
            for(int k=0;k<128;++k) if(held[(size_t)k]>0) list[m++]=k;
            if(m) for(int i=0;i<nowCount;++i) now[(size_t)i].note=list[random.nextInt(m)];
        }
        if(roll(cOctaves)){const int j[]={-12,12,12,24};const int by=j[random.nextInt(4)];for(int i=0;i<nowCount;++i) now[(size_t)i].note+=by;}
        if(roll(cRatchet)){const int h[]={2,3,4,4,6,8};hits=jmax(hits,h[random.nextInt(6)]);}
        if(roll(cReverse)) nowReverse=true;
        if(roll(cStutter)){spice.stutter=true;spice.length=random.nextFloat();}
        spice.tape=roll(cTape);
        spice.slice=roll(cSlice);
        spice.where=random.nextFloat();
        spice.half=roll(cHalf);
        spice.drift=(random.nextFloat()*2-1)*amount*chaos[cDrift];
        if(chaos[cPanner]>0) spice.pan=(random.nextFloat()*2-1)*amount*chaos[cPanner];
    }
    // Nearest note of the chosen scale, looking down first.
    int inScale(int note) const{
        for(int d=0;d<12;++d) for(int s:{-d,d}) if(scale>>(((note+s-key)%12+12)%12)&1) return note+s;
        return note;
    }
    int loadedSlots(int* list) const{
        int num=0;
        for(int i=0;i<slots;++i) if((liveSlot(i)||sample[(size_t)i].getNumSamples()>1)&&!edits[(size_t)i].mute) list[num++]=i;
        return num;
    }
    void pickSlot(int mode){
        int list[maxSlots];
        const int num=loadedSlots(list);
        nowSlot=num==0?-1:list[mode==2?random.nextInt(num):count%num];
    }
    void fire(int mode,int glide,int key_){
        int list[maxSlots];
        int num=loadedSlots(list);
        if(!num||!nowCount) return;
        if(mode!=0){list[0]=nowSlot;num=1;}
        for(int i=0;i<nowCount;++i){
            if(shape==1&&i!=hit%nowCount) continue;                     // Cascade plays one note per hit
            const int note=inScale(now[(size_t)i].note+transpose-(shape==3?12*hit:0));
            for(int j=0;j<num;++j){
                const auto slot=(size_t)list[j];
                if(random.nextFloat()*100.f>=edits[slot].sound[sPlays]) continue;
                Voice* target=freeVoice();
                const double goal=std::pow(2.,(note-(int)slotRaw[slot].root->load())/12.)*(liveSlot((int)slot)?1.:fileRate[slot]/rate);
                begin(*target,(int)slot,goal,now[(size_t)i].vel);
                auto& v=*target;
                v.key=key_;
                const double inc=v.inc;
                if(shape==2) v.wait+=(int)(i*.014*rate);                 // Strum
                if(shape==4){                                            // Swarm: detuned, spread copies
                    v.inc*=std::pow(2.,(i-1.5)*.13/12.);
                    v.vel*=.6f;
                    setPan(v,edits[slot].sound[sPan]*.01f+(i-1.5f)*.55f);
                }
                if(spice.pan!=0) setPan(v,edits[slot].sound[sPan]*.01f+spice.pan);
                if(spice.drift!=0) v.inc*=std::pow(2.,spice.drift/12.);
                if(spice.half) v.inc*=.5;
                if(spice.slice){const double skip=spice.where*.7*v.length;v.length=jmax(128.,v.length-skip);if(!v.backwards&&!v.live) v.first=jmin(v.first+skip,sample[slot].getNumSamples()-v.length);}
                if(spice.stutter) v.loop=jlimit(64.,v.length,(.012+.07*spice.length)*rate*v.inc);
                if(nowReverse) v.revFrom=jmax(2.,stepSamples*v.inc);
                if(spice.tape){
                    v.glideLeft=(int)jmax(1.,stepSamples);
                    v.mult=std::pow(.12,1./v.glideLeft);
                }else if(glide>0&&lastNote>=0&&nowCount==1){
                    v.inc*=std::pow(2.,(lastNote-note)/12.);
                    v.mult=std::pow(inc/(inc*std::pow(2.,(lastNote-note)/12.)),1./glide);
                    v.glideLeft=glide;
                }
                if(v.live) aim(v,sinceBlock);
            }
        }
        lastNote=inScale(now[0].note+transpose);
    }
    AudioFormatManager formats;
    std::array<AudioBuffer<float>,maxSlots> sample;
    SpinLock lock;
    CriticalSection uiLock;
    std::array<std::vector<float>,maxSlots> peaks;
    std::array<String,maxSlots> path;
    std::array<float,128> held{};
    std::array<Voice,128> voices;
    std::array<SlotRaw,maxSlots> slotRaw{};
    std::array<StepRaw,maxSteps> stepRaw{};
    std::array<Note,128> now{};
    std::array<int,128> stamp{};
    std::array<bool,128> down{};
    int nowCount=0,nowSlot=0,hit=0,hits=1,stamps=0,slots=3;
    bool nowReverse=false,wasLatched=false;
    Effects effects;
    std::set<String> locks;
    // Live input
    AudioBuffer<float> tape{2,16},dry{2,16};
    std::array<std::atomic<float>*,8> inRaw{};
    std::array<std::atomic<float>,300> scope{};
    std::atomic<int> scopeAt{0};
    SmoothedValue<float> smoothMix;
    juce::int64 head=0,onset=-1;
    double quietFor=1e9,sinceBlock=0;
    float env=0,slow=0,scopePeak=0;
    int scopeCount=0,autoRoot=-1,autoChord=0;
    bool frozen=false,frozeQuiet=false;
    int pieceAt=0;
    Spice spice;
    std::array<std::atomic<float>*,12> fxRaw{},chaosRaw{};
    std::array<float,12> chaos{};
    int shape=0,walk=0,key=0,scale=0xfff,transpose=0;
    std::array<Edit,maxSlots> edits;
    std::array<bool,maxSlots> missing{};
    std::array<bool,128> pedalled{};
    bool sustain=false,wasRunning=false;
    int chordRoot=60;
    SmoothedValue<float> smoothGain;
    std::array<SmoothedValue<float>,maxSlots> smoothVol;
    juce::Random random;
    std::array<double,maxSlots> fileRate=[]{std::array<double,maxSlots> a{};a.fill(44100);return a;}();
    double rate=44100,pos=0,bend=0,bendStep=0,stepSamples=0;
    int bendLeft=0,count=0,lastNote=-1;
    juce::int64 lastStep=0;
    bool stutter=false;
};
#include "Editor.h"
AudioProcessorEditor* ArpProcessor::createEditor(){return new ArpEditor(*this);}
AudioProcessor* JUCE_CALLTYPE createPluginFilter(){return new ArpProcessor();}
