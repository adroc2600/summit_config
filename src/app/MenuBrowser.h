#pragma once
#include "Oled.h"

namespace summit {
// Always read from the selected part. Initial settings are documentation only.
class MenuBrowser final : public Component, private ListBoxModel {
    const Session& session;
    const Part& part;
    std::array<TextButton,12> sections;
    StringArray titles{"Voice","Osc","Env","LFO","Arp/Clock","FX","Mod","FX Mod","Single","Multi","Save","Settings"};
    String section{"Osc"}, title, origin;
    TextEditor search, detail;
    TextButton decrement{"Value -"},increment{"Value +"};
    const MenuField* selectedField() const {
        const int index=fields.getSelectedRow();
        return index>=0 && size_t(index)<rows.size() ? rows[size_t(index)] : nullptr;
    }
    void updateButtons() {
        const auto* f=selectedField();
        const int id=f ? f->parameter : -1;
        const auto value=f ? session.menuValue(part,*f) : std::nullopt;
        const bool active=value && session.canEdit(part,id);
        decrement.setEnabled(active && *value>registry[id].low);
        increment.setEnabled(active && *value<registry[id].high);
    }
    std::vector<const MenuField*> rows;
    ListBox fields{"Summit menu fields",this};

    void rebuild() {
        const auto term=search.getText().trim();
        rows.clear();
        for (auto& f:menuFields) {
            if (term.isEmpty() ? str(f.menu)==section :
                (str(f.menu)+" "+str(f.group)+" "+str(f.field)).containsIgnoreCase(term)) rows.push_back(&f);
        }
        for (auto& button:sections)
            button.setToggleState(term.isEmpty() && button.getButtonText()==section,dontSendNotification);
        fields.deselectAllRows();
        fields.updateContent();
        if (!rows.empty()) fields.selectRow(0);
        fields.setVerticalPosition(0);
        updateDetail();
        repaint();
    }
    void updateDetail() {
        updateButtons();
        const auto i=fields.getSelectedRow();
        if (i<0 || i>=getNumRows()) { detail.setText("Select a row to see the full range and notes.",false); return; }
        const auto& f=*rows[size_t(i)];
        auto description=str(f.menu)+"  /  "+str(f.group)+"  /  "+str(f.field);
        hardware::Oled location;
        if (location.select(f) && !location.matrix() && location.size()>1 && f.menu!="Save") {
            description+="    Page "+String(location.index()+1)+"/"+String(location.size());
            if (!session.simulated) description+="    Use Page on the Summit";
        }
        if (f.parameter>=0 && registry[f.parameter].first>=0) description+="    "+str(registry[f.parameter].address());
        if (!f.options.empty()) description+="\n"+str(f.options);
        if (!f.notes.empty()) description+="\n"+str(f.notes);
        if (f.menu=="Mod" || f.menu=="FX Mod")
            description+="\nNumbers show raw codes. Verified labels appear beside them. Choice lists are alphabetical.";
        detail.setText(description,false);
        detail.setCaretPosition(0);
    }
    int getNumRows() override {return int(rows.size());}
    void selectedRowsChanged(int) override {updateDetail();}
    void listBoxItemClicked(int i,const MouseEvent&) override { returnKeyPressed(i); }
    void returnKeyPressed(int i) override {
        if (i>=0 && i<getNumRows() && onSelect) onSelect(*rows[size_t(i)]);
    }

    std::pair<String,String> reading(const MenuField& f) const {
        const bool single=f.menu=="Single";
        if (f.menu=="Settings" && f.group=="MIDI" && session.routing.valid()) {
            if (f.field=="Globl Chan") return {String(session.routing.global),"App route"};
            if (f.field=="PartA Chan" && session.routing.multi) return {String(session.routing.a),"App route"};
            if (f.field=="PartB Chan" && session.routing.multi) return {String(session.routing.b),"App route"};
        }
        if ((single || f.menu=="Multi") && f.group=="Patch" && single!=session.routing.multi) {
            if (f.field=="Name") return {title,origin};
            if (f.field=="Category") return {"All","App filter"};
            if (f.field=="Number" && !session.displayedSlot() && session.program && session.programChannel==session.routing.global)
                return {String(*session.program).paddedLeft('0',3),"MIDI"};
            if (auto slot=session.displayedSlot()) {
                if (f.field=="Bank") return {String::charToString("ABCD"[slot->bank-1]),origin};
                if (f.field=="Number") return {String(slot->number).paddedLeft('0',3),origin};
            }
        }
        if (const auto* patch=session.activeMulti(); patch && f.menu=="Multi" && f.field=="Name"
            && (f.group=="Part A selection" || f.group=="Part B selection"))
            return {str(patch->partNames[f.group=="Part B selection"]),origin};
        const auto value=session.menuValue(part,f);
        if (!value) return {str("—"),f.kind=="manual" || f.kind=="action" ? "Hardware" : "No data"};
        const auto* state=session.menuState(part,f);
        String source=state && state->pending ? "Pending" : session.simulated ? "Sim" : state && state->live ? "MIDI" :
                      state && state->local ? "Local" : session.hasCurrent() ? "Summit" : "Backup";
        auto text=hardware::oledValue(session,part,f);
        if ((f.menu=="Mod" || f.menu=="FX Mod") && f.field!="Depth" && !matrixLabel(f,*value).empty())
            text+=" ("+String(*value)+")";
        return {text,source};
    }

    void columns(Graphics& g, Rect r, const MenuField* item) const {
        auto col=[&](int w,const String& content,Colour color,bool bold=false){
            label(g,r.removeFromLeft(w).withTrimmedRight(8),content,item?15:13,color,bold);
        };
        auto [text,source]=item ? reading(*item) : std::pair<String,String>{"VALUE","SOURCE"};
        const int w=r.getWidth();
        const bool filtering=search.getText().trim().isNotEmpty();
        const auto group=item ? (filtering ? str(item->menu)+" / "+str(item->group) : str(item->group)) : "GROUP";
        col(w*21/100,group,soft);
        col(w*18/100,item?str(item->field):"FIELD",textColour,true);
        col(w*16/100,text,item ? mint : soft,true);
        col(w*13/100,source,(source=="Backup" || source=="Summit") ? blue : soft);
        col(w*13/100,item?(item->initial.empty()?str("—"):str(item->initial)):"GUIDE INIT",purple);
        col(r.getWidth(),item?str(item->options):"RANGE / OPTIONS",soft);
    }
    void paintListBoxItem(int i,Graphics& g,int w,int h,bool selected) override {
        if (i<0 || i>=getNumRows()) return;
        if (selected) {
            g.fillAll(Colour(0xff203e4b));
            g.setColour(mint);
            g.fillRect(0,0,3,h);
        } else if (i%2==1) g.fillAll(Colour(0xff20252e));
        columns(g,Rect(14,0,w-18,h),rows[size_t(i)]);
    }
public:
    std::function<void(const MenuField&,int)> onStep;
    std::function<void(const MenuField&)> onSelect;
    std::function<const MenuField*(const String&)> recall;
    MenuBrowser(const Session& s,const Part& p) : session(s),part(p) {
        for (int i=0;i<titles.size();++i) {
            auto& button=sections[size_t(i)];
            button.setButtonText(titles[i]);
            button.onClick=[this,i]{
                open(titles[i]);
                if (const auto* field=recall ? recall(section) : nullptr) select(*field);
                if (auto* f=selectedField(); f && onSelect) onSelect(*f);
            };
            addAndMakeVisible(button);
        }
        for (auto* button:{&decrement,&increment}) {
            addAndMakeVisible(button);
            button->onClick=[this,button] {
                if (auto* f=selectedField(); f && onStep) onStep(*f,button==&increment?1:-1);
            };
        }
        addAndMakeVisible(search);
        search.setTextToShowWhenEmpty("Search all 314 fields",soft);
        search.onTextChange=[this]{rebuild();};
        search.onEscapeKey=[this]{open(section);};
        fields.setColour(ListBox::backgroundColourId,surface);
        fields.setRowHeight(33);
        fields.setMultipleSelectionEnabled(false);
        addAndMakeVisible(fields);
        detail.setMultiLine(true);
        detail.setReadOnly(true);
        detail.setColour(TextEditor::backgroundColourId, surface);
        detail.setFont(font(14));
        addAndMakeVisible(detail);
        rebuild();
    }
    ~MenuBrowser() override { fields.setModel(nullptr); }
    void open(String name) {
        if (titles.contains(name)) section=name;
        search.setText({},false);
        rebuild();
    }
    bool select(const MenuField& field) {
        if (section!=str(field.menu)) open(str(field.menu));
        for (int i=0;i<int(rows.size());++i) if (rows[i]==&field) {
            fields.selectRow(i);
            fields.scrollToEnsureRowIsOnscreen(i);
            return selectedField()==&field;
        }
        return false;
    }
    bool searching() const {return search.getText().trim().isNotEmpty();}
    bool follow(int id) {
        if (id<0 || searching()) return false;
        for (const auto& field:menuFields) if (field.parameter==id) return select(field);
        return false;
    }
    void update(String name,String source) {
        updateButtons();
        title=std::move(name);
        origin=std::move(source);
        fields.repaint();
        repaint();
    }
    void resized() override {
        auto r=getLocalBounds();
        auto nav=r.removeFromLeft(153);
        const int h=jmin(48,nav.getHeight()/int(sections.size()));
        for (auto& b:sections) b.setBounds(nav.removeFromTop(h).withTrimmedBottom(5).withTrimmedRight(13));
        search.setBounds(r.removeFromTop(44).removeFromRight(244).withHeight(34));
        auto bottom=r.removeFromBottom(jlimit(102,150,getHeight()/5));
        auto buttons=bottom.removeFromRight(120).withTrimmedLeft(10);
        decrement.setBounds(buttons.removeFromTop(36));
        buttons.removeFromTop(6);
        increment.setBounds(buttons.removeFromTop(36));
        detail.setBounds(bottom);
        fields.setBounds(r.withTrimmedTop(32).withTrimmedBottom(9));
    }
    void paint(Graphics& g) override {
        auto top=getLocalBounds().withTrimmedLeft(153).withHeight(34).withRight(search.getX()-8);
        const auto caption=search.getText().trim().isEmpty()?section:String("Results");
        label(g,top.removeFromLeft(165),caption+"   /   "+String(rows.size()),20,mint,true);
        label(g,top,String(part==Part::single?"Single":part==Part::a?"Part A":"Part B")+"    "+title,16,textColour,true);
        auto heading=fields.getBounds().translated(0,-32).withHeight(32);
        if (!rows.empty()) columns(g,heading.withTrimmedLeft(14).withTrimmedRight(18),nullptr);
        else label(g,heading,"No matching fields",15,orange);
    }
    bool checkInventory() {
        size_t count=0;
        for (auto& name:titles) {
            open(name);
            if (rows.empty()) return false;
            count+=rows.size();
        }
        search.setText("Oscillator 2 BendRange",false);
        rebuild();
        bool ok=count==std::size(menuFields) && rows.size()==1;
        open("Osc");
        return ok;
    }
};
} // namespace summit
