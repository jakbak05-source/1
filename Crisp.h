#pragma once
// Fits a console picture to the exact pixels of the window. Every screen pixel is the average of
// the picture pixels under it, so thin seams and symbols stay sharp at any window size.
namespace crisp {
struct Fitted{juce::Image image;juce::Rectangle<float> place;};
// toScreen takes the drawing's own units to screen pixels (scale and offset only).
inline Fitted fit(const juce::Image& source,juce::Rectangle<float> place,const juce::AffineTransform& toScreen){
    const auto r=place.transformedBy(toScreen);
    if(source.isNull()||r.getWidth()>=(float)source.getWidth()||r.isEmpty()) return {source,place};
    const auto src=source.convertedToFormat(juce::Image::ARGB);
    const auto box=r.getSmallestIntegerContainer();
    const int w=box.getWidth(),h=box.getHeight(),sw=src.getWidth(),sh=src.getHeight();
    struct Span{int from;std::vector<float> weight;};
    auto spans=[](int count,int start,float origin,float size,int total){
        std::vector<Span> s((size_t)count);
        const double k=total/(double)size;
        for(int i=0;i<count;++i){
            const double a=(start+i-(double)origin)*k,b=a+k;
            const int first=(int)std::floor(a),last=(int)std::ceil(b);
            s[(size_t)i].from=first;
            for(int n=first;n<last;++n) s[(size_t)i].weight.push_back((float)((juce::jmin(b,n+1.)-juce::jmax(a,(double)n))/k));
        }
        return s;
    };
    const auto across=spans(w,box.getX(),r.getX(),r.getWidth(),sw),down=spans(h,box.getY(),r.getY(),r.getHeight(),sh);
    juce::Image::BitmapData in(src,juce::Image::BitmapData::readOnly);
    std::vector<float> rows((size_t)(w*sh*4),0.f);
    for(int y=0;y<sh;++y) for(int x=0;x<w;++x){
        auto* to=&rows[(size_t)((y*w+x)*4)];
        const auto& s=across[(size_t)x];
        for(size_t n=0;n<s.weight.size();++n){
            const int at=s.from+(int)n;
            if(at<0||at>=sw) continue;
            const auto* p=in.getPixelPointer(at,y);
            for(int c=0;c<4;++c) to[c]+=s.weight[n]*(float)p[c];
        }
    }
    std::vector<float> all((size_t)(w*h*4),0.f);
    for(int y=0;y<h;++y){
        const auto& s=down[(size_t)y];
        for(size_t n=0;n<s.weight.size();++n){
            const int at=s.from+(int)n;
            if(at<0||at>=sh) continue;
            const auto* from=&rows[(size_t)(at*w*4)];auto* to=&all[(size_t)(y*w*4)];
            for(int i=0;i<w*4;++i) to[i]+=s.weight[n]*from[i];
        }
    }
    juce::Image out(juce::Image::ARGB,w,h,true);
    juce::Image::BitmapData dest(out,juce::Image::BitmapData::writeOnly);
    const int row=w*4;
    juce::uint32 seed=71;
    for(int y=0;y<h;++y) for(int x=0;x<w;++x){
        const int i=(y*w+x)*4;
        const bool inside=x>0&&y>0&&x<w-1&&y<h-1&&all[(size_t)i+3]>254.5f&&all[(size_t)(i-row)+3]>254.5f&&all[(size_t)(i+row)+3]>254.5f&&all[(size_t)i-1]>254.5f&&all[(size_t)i+7]>254.5f;
        seed=seed*1664525u+1013904223u;
        const float grain=((float)(seed>>24)/255.f-.5f)*2.2f;   // a hint of moulded plastic, and no banding
        auto* p=dest.getPixelPointer(x,y);
        for(int c=0;c<4;++c){
            float v=all[(size_t)(i+c)];
            if(inside&&c<3) v+=.22f*(4*v-all[(size_t)(i+c-4)]-all[(size_t)(i+c+4)]-all[(size_t)(i+c-row)]-all[(size_t)(i+c+row)])*.5f+grain;
            p[c]=(juce::uint8)juce::jlimit(0,255,juce::roundToInt(v));
        }
    }
    return {out,box.toFloat().transformedBy(toScreen.inverted())};
}
inline void draw(juce::Graphics& g,const Fitted& f,juce::Point<float> by={}){
    if(f.image.isNull()) return;
    g.setOpacity(1.f);
    g.setImageResamplingQuality(juce::Graphics::highResamplingQuality);
    g.drawImage(f.image,f.place+by);
}
}
