#pragma once
// The master effects, in signal order: drive, crush, filter, pump, width, delay, reverb, limiter.
struct Effects {
    struct Settings {
        float cutoff=20000,res=0,drive=0,crush=0,width=1,pump=0,delayBeats=.75f,feedback=.35f,delayMix=0,size=.5f,verbMix=0;
        int type=0;
        bool limit=false;
    };
    void prepare(double sr,int block){
        rate=sr;
        line.setSize(2,(int)(sr*4)+4);
        wet.setSize(2,jmax(16,block));
        reverb.setSampleRate(sr);
        reset();
    }
    void reset(){
        line.clear();
        reverb.reset();
        s1[0]=s1[1]=s2[0]=s2[1]=hold[0]=hold[1]=0;
        write=0; holdLeft=0; squash=1; delayTime=-1; now=Settings(); first=true;
    }
    void process(AudioBuffer<float>& out,const Settings& to,double beat,double beatsPerSample){
        const int channels=jmin(2,out.getNumChannels());
        if(first){now=to;first=false;}
        const float slew=(float)(1.-std::exp(-1./(.02*rate)));
        const double target=jlimit(1.,(double)line.getNumSamples()-3,to.delayBeats/beatsPerSample);
        if(delayTime<0) delayTime=target;
        const double glide=1.-std::exp(-1./(.12*rate));
        const bool filtering=to.type!=0||to.cutoff<19900||now.cutoff<19900||to.res>0;
        const float bits=std::pow(2.f,15.f-12.f*std::sqrt(to.crush));
        const int every=1+roundToInt(to.crush*to.crush*28);
        for(int start=0;start<out.getNumSamples();start+=wet.getNumSamples()){
            const int count=jmin(wet.getNumSamples(),out.getNumSamples()-start);
            for(int i=0;i<count;++i){
                now.drive+=(to.drive-now.drive)*slew;
                now.width+=(to.width-now.width)*slew;
                now.pump+=(to.pump-now.pump)*slew;
                now.feedback+=(to.feedback-now.feedback)*slew;
                now.delayMix+=(to.delayMix-now.delayMix)*slew;
                now.verbMix+=(to.verbMix-now.verbMix)*slew;
                now.res+=(to.res-now.res)*slew;
                now.cutoff+=(to.cutoff-now.cutoff)*slew;
                float x[2]={out.getSample(0,start+i),0};
                x[1]=channels>1?out.getSample(1,start+i):x[0];
                if(now.drive>.0005f){
                    const float push=1+now.drive*now.drive*30,trim=1.f/std::pow(push,.55f);
                    for(auto& v:x) v+=(std::tanh(v*push)*trim-v)*jmin(1.f,now.drive*4);
                }
                if(to.crush>.001f){
                    if(--holdLeft<=0){holdLeft=every;for(int c=0;c<2;++c) hold[c]=std::round(x[c]*bits)/bits;}
                    x[0]=hold[0]; x[1]=hold[1];
                }
                if(filtering){
                    if((i&7)==0){
                        g=std::tan(MathConstants<float>::pi*jlimit(20.f,(float)rate*.45f,now.cutoff)/(float)rate);
                        k=2.f-1.88f*now.res;
                        a1=1.f/(1.f+g*(g+k));
                    }
                    for(int c=0;c<2;++c){
                        const float v3=x[c]-s2[c],v1=a1*s1[c]+g*a1*v3,v2=s2[c]+g*v1;
                        s1[c]=2*v1-s1[c]; s2[c]=2*v2-s2[c];
                        x[c]=to.type==0?v2:to.type==1?x[c]-k*v1-v2:k*v1;
                    }
                }
                if(now.pump>.001f){
                    const double b=beat+(start+i)*beatsPerSample;
                    const float phase=(float)(b-std::floor(b)),dip=jmax(0.f,1.f-phase*1.7f);
                    const float level=1.f-now.pump*dip*dip*(phase<.01f?phase*100.f:1.f);
                    x[0]*=level; x[1]*=level;
                }
                if(channels>1){
                    const float mid=(x[0]+x[1])*.5f,side=(x[0]-x[1])*.5f*now.width;
                    x[0]=mid+side; x[1]=mid-side;
                }
                delayTime+=(target-delayTime)*glide;
                const int size=line.getNumSamples();
                double at=write-delayTime;
                if(at<0) at+=size;
                const int a=(int)at,b=(a+1)%size;
                const float t=(float)(at-a);
                const float left=line.getSample(0,a)*(1-t)+line.getSample(0,b)*t,right=line.getSample(1,a)*(1-t)+line.getSample(1,b)*t;
                // Echoes swap sides each time round.
                line.setSample(0,write,std::tanh((x[0]+x[1])*.5f*(now.delayMix>.0005f?1.f:0.f)+right*now.feedback));
                line.setSample(1,write,std::tanh(left*now.feedback));
                write=(write+1)%size;
                x[0]+=(left+(channels>1?0:right))*now.delayMix; x[1]+=right*now.delayMix;
                for(int c=0;c<channels;++c) out.setSample(c,start+i,x[c]);
                wet.setSample(0,i,x[0]*now.verbMix);
                wet.setSample(1,i,x[1]*now.verbMix);
            }
            if(to.verbMix>0||now.verbMix>.0005f||ringing>0){
                ringing=to.verbMix>0||now.verbMix>.0005f?(int)(rate*8):ringing-count;
                Reverb::Parameters p;
                p.roomSize=.35f+to.size*.62f; p.damping=.35f; p.wetLevel=.9f; p.dryLevel=0; p.width=1;
                reverb.setParameters(p);
                reverb.processStereo(wet.getWritePointer(0),wet.getWritePointer(1),count);
                for(int c=0;c<channels;++c) out.addFrom(c,start,wet,c,0,count);
            }
        }
        now.cutoff=std::abs(now.cutoff-to.cutoff)<1?to.cutoff:now.cutoff;
        if(to.limit){
            const float recover=(float)(1.-std::exp(-1./(.12*rate)));
            for(int i=0;i<out.getNumSamples();++i){
                float peak=0;
                for(int c=0;c<channels;++c) peak=jmax(peak,std::abs(out.getSample(c,i)));
                const float need=peak>.97f?.97f/peak:1.f;
                squash=need<squash?need:squash+(1-squash)*recover;
                for(int c=0;c<channels;++c) out.setSample(c,i,out.getSample(c,i)*jmin(squash,need));
            }
        }
    }
private:
    Settings now;
    AudioBuffer<float> line,wet;
    Reverb reverb;
    double rate=44100,delayTime=-1;
    float s1[2]{},s2[2]{},hold[2]{},g=0,k=2,a1=1,squash=1;
    int write=0,holdLeft=0,ringing=0;
    bool first=true;
};
