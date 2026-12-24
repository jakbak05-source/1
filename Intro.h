#pragma once
// The boot video: a run of pictures and a sound, both built into the plugin.
// Settings chooses when it plays: the first time the window is opened in a project, every time, or never.
namespace intro {
inline std::unique_ptr<juce::PropertiesFile> settings(const juce::String& app){
    juce::PropertiesFile::Options o;
    o.applicationName=app;o.filenameSuffix="settings";o.folderName="Pilgrim";o.osxLibrarySubFolder="Application Support";
    return std::make_unique<juce::PropertiesFile>(o);
}
enum Mode{firstOpen,everyOpen,never};
inline int mode(const juce::String& app){return juce::jlimit(0,2,settings(app)->getIntValue("bootVideo",firstOpen));}
inline void choose(const juce::String& app,int m){auto s=settings(app);s->setValue("bootVideo",m);s->save();}
inline const char* label(int m){return m==firstOpen?"First open":m==everyOpen?"Every open":"Off";}
// "seen" is saved with the project, so an old project doesn't play it again.
inline bool due(const juce::String& app,std::atomic<bool>& seen){
    const int m=mode(app);
    const bool before=seen.exchange(true);
    return m==everyOpen||(m==firstOpen&&!before);
}
class Sound {
public:
    Sound(const void* d,int n):source(d),size(n){}
    void begin(){
        if(state.load()!=idle) return;
        if(data.getNumSamples()==0){
            juce::OggVorbisAudioFormat format;
            std::unique_ptr<juce::AudioFormatReader> r(format.createReaderFor(new juce::MemoryInputStream(source,(size_t)size,false),true));
            if(r==nullptr) return;
            rate=r->sampleRate;
            data.setSize(2,(int)r->lengthInSamples);
            r->read(&data,0,data.getNumSamples(),0,true,true);
        }
        started=juce::Time::getMillisecondCounterHiRes();
        state.store(waiting);
    }
    void stop(){if(state.load()!=idle) state.store(ending);}
    // Audio thread. The song always wins: the sound fades as soon as the DAW plays or renders.
    void mix(juce::AudioBuffer<float>& out,double hostRate,bool busy){
        int s=state.load();
        if(s==idle) return;
        if(s==waiting){
            position=(juce::Time::getMillisecondCounterHiRes()-started.load())*.001*rate;
            level=.4f;
            state.compare_exchange_strong(s,playing);
        }
        const bool fade=busy||state.load()==ending;
        const double step=rate/hostRate;
        const float drop=.4f/(float)(hostRate*.03);
        const int last=data.getNumSamples()-2;
        for(int i=0;i<out.getNumSamples();++i){
            if(fade) level-=drop;
            if(level<=0||position>=last){state.store(idle);return;}
            const int a=(int)position;const float t=(float)(position-a);
            for(int c=0;c<juce::jmin(2,out.getNumChannels());++c){
                const auto* d=data.getReadPointer(c);
                out.addSample(c,i,level*(d[a]+t*(d[a+1]-d[a])));
            }
            position+=step;
        }
    }
private:
    enum{idle,waiting,playing,ending};
    const void* source;int size;
    juce::AudioBuffer<float> data;
    double rate=44100,position=0;
    float level=0;
    std::atomic<double> started{0};
    std::atomic<int> state{idle};
};
class Player final:public juce::Component,private juce::Timer {
public:
    Player(const void* d,int n):bytes(static_cast<const char*>(d)),size(n){setOpaque(true);setTitle("Boot video. Click to skip.");setMouseCursor(juce::MouseCursor::PointingHandCursor);}
    std::function<void()> onStart,onFrame,onEnd;
    juce::Colour edge{juce::Colours::black};
    void begin(){
        if(size<12||std::memcmp(bytes,"ARPV",4)!=0) return;
        fps=(int)juce::ByteOrder::littleEndianInt(bytes+4);
        const int count=(int)juce::ByteOrder::littleEndianInt(bytes+8);
        int at=12+4*count;
        frames.clear();
        for(int i=0;i<count;++i){
            const int n=(int)juce::ByteOrder::littleEndianInt(bytes+12+4*i);
            frames.push_back({at,n});
            at+=n;
        }
        if(at>size||frames.empty()) return;
        began=-1;loaded=-1;
        show(0);
        setVisible(true);toFront(false);
        startTimerHz(60);
    }
    void stop(){
        if(!isTimerRunning()) return;
        stopTimer();setVisible(false);picture=juce::Image();
        if(onEnd) onEnd();
    }
    void paint(juce::Graphics& g) override{
        g.fillAll(edge);
        g.setImageResamplingQuality(juce::Graphics::highResamplingQuality);
        g.drawImage(picture,getLocalBounds().toFloat());
    }
    void mouseDown(const juce::MouseEvent&) override{stop();}
private:
    void timerCallback() override{
        if(!isShowing()) return;
        const double now=juce::Time::getMillisecondCounterHiRes();
        if(began<0){began=now;if(onStart) onStart();}
        const int i=(int)((now-began)*.001*fps);
        if(i>=(int)frames.size()) stop(); else show(i);
    }
    void show(int i){
        while(i>0&&frames[(size_t)i].second==0) --i;   // an empty entry repeats the picture before it
        if(i==loaded) return;
        loaded=i;
        picture=juce::ImageFileFormat::loadFrom(bytes+frames[(size_t)i].first,(size_t)frames[(size_t)i].second);
        if(picture.isValid()) edge=picture.getPixelAt(3,3);
        repaint();
        if(onFrame) onFrame();
    }
    const char* bytes;int size;
    std::vector<std::pair<int,int>> frames;
    int fps=30,loaded=-1;
    double began=-1;
    juce::Image picture;
};
}
