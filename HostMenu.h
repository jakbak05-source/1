#pragma once
// The right-click menu on every control. The DAW's own entries (in FL Studio: create
// automation clip, edit events, link to controller) come first, then lock and reset.
namespace hostmenu {
using Param=juce::AudioProcessorParameter;
struct Extra{juce::String name;std::function<void()> run;};
inline void setTo(Param& q,float v){q.beginChangeGesture();q.setValueNotifyingHost(v);q.endChangeGesture();}
inline juce::PopupMenu forParameter(juce::Component& at,Param* q,std::vector<Extra> extras,std::vector<std::shared_ptr<juce::HostProvidedContextMenu>>& keep){
    juce::PopupMenu m;
    if(q==nullptr) return m;
    m.addItem(q->getName(64),false,false,std::function<void()>());
    m.addSeparator();
    bool given=false;
    auto* editor=dynamic_cast<juce::AudioProcessorEditor*>(&at);
    if(editor==nullptr) editor=at.findParentComponentOfClass<juce::AudioProcessorEditor>();
    if(editor!=nullptr) if(auto* context=editor->getHostContext())
        if(auto offered=context->getContextMenuForParameter(q)){
            std::shared_ptr<juce::HostProvidedContextMenu> host(std::move(offered));
            keep.push_back(host);
            auto items=host->getEquivalentPopupMenu();
            if(items.getNumItems()>0) for(juce::PopupMenu::MenuItemIterator it(items);it.next();) m.addItem(it.getItem());
            else m.addItem("DAW menu...",[host,safe=juce::Component::SafePointer<juce::AudioProcessorEditor>(editor)]{
                if(safe!=nullptr) host->showNativeMenu(safe->getMouseXYRelative());});
            given=true;
        }
    // Hosts without a menu of their own still follow the last control that moved.
    if(!given) m.addItem("Make last tweaked (for automation)",[q]{
        const float v=q->getValue();
        q->beginChangeGesture();
        q->setValueNotifyingHost(v>.5f?v-.002f:v+.002f);
        q->setValueNotifyingHost(v);
        q->endChangeGesture();
    });
    m.addSeparator();
    for(auto& x:extras) m.addItem(x.name,x.run);
    m.addItem("Reset to default",[q]{setTo(*q,q->getDefaultValue());});
    return m;
}
inline void open(juce::Component& at,juce::PopupMenu m,std::vector<std::shared_ptr<juce::HostProvidedContextMenu>> keep){
    m.setLookAndFeel(&at.getLookAndFeel());
    m.showMenuAsync(juce::PopupMenu::Options().withDeletionCheck(at),[keep](int){});
}
inline void show(juce::Component& at,Param* q,std::vector<Extra> extras={}){
    if(q==nullptr) return;
    std::vector<std::shared_ptr<juce::HostProvidedContextMenu>> keep;
    auto m=forParameter(at,q,std::move(extras),keep);
    open(at,m,keep);
}
}
