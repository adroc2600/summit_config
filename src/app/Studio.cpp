#include "HardwarePanel.h"
#include "Devices.h"
#include "PatchNames.h"
#include "MenuBrowser.h"
#include "ModMap.h"
#include "Shapes.h"
#include "NoteMonitor.h"
#include <chrono>
#include <future>

namespace summit {
namespace {
TimeMs nowMs() {
    using namespace std::chrono;
    return duration_cast<milliseconds>(steady_clock::now().time_since_epoch()).count();
}

void panel(Graphics& g, Rect r, const String& title, Colour accent) {
    g.setColour(surface);
    g.fillRoundedRectangle(r.toFloat(), 10);
    g.setColour(edge);
    g.drawRoundedRectangle(r.toFloat().reduced(.5f), 10, 1);
    auto heading = r.reduced(17, 6).removeFromTop(28);
    g.setColour(accent);
    g.fillRoundedRectangle(heading.getX(), heading.getY()+8, 3, 12, 1.5f);
    heading.removeFromLeft(11);
    label(g, heading, title, 13.5f, accent, true);
}

String preview(const Bytes& bytes, size_t count) {
    return String(hex(std::span<const Byte>(bytes).first(std::min(count, bytes.size()))))
        + (bytes.size() > count ? str(" …") : String{});
}

class Monitor final : public Component, private ListBoxModel {
    Session& session;
    ListBox list{"MIDI events", this};
    TextEditor details;
    TextButton pause{"Pause view"}, clear{"Clear"}, save{"Export log"};
    std::vector<Record> frozen;
    int count = 0;
    bool paused = false;
public:
    explicit Monitor(Session& s) : session(s) {
        for (auto* item : std::initializer_list<Component*>{&list,&details,&pause,&clear,&save}) addAndMakeVisible(item);
        list.setColour(ListBox::backgroundColourId, surface);
        list.setRowHeight(27);
        details.setReadOnly(true);
        details.setMultiLine(true);
        details.setFont(Font(FontOptions(Font::getDefaultMonospacedFontName(), 14.f, Font::plain)));
        details.setText("Select a row to inspect its raw MIDI bytes. Export the log for complete data.");
        clear.onClick = [this] {
            session.clearLog();
            frozen.clear();
            list.deselectAllRows();
            details.clear();
            update();
        };
        pause.onClick = [this] {
            paused = !paused;
            if (paused) frozen.assign(session.log.begin(), session.log.end());
            else frozen.clear();
            pause.setButtonText(paused ? "Resume" : "Pause view");
            list.deselectAllRows();
            update();
        };
        save.onClick = [this] { exportNow(); };
    }
    std::function<void()> exportNow;
    void update() {
        count = int(paused ? frozen.size() : session.log.size());
        list.updateContent();
        if (!paused && count > 0) list.scrollToEnsureRowIsOnscreen(count - 1);
        list.repaint();
        repaint();
    }
    void resized() override {
        auto r = getLocalBounds();
        auto bar = r.removeFromTop(40);
        save.setBounds(bar.removeFromRight(116).reduced(3, 3));
        clear.setBounds(bar.removeFromRight(80).reduced(3, 3));
        pause.setBounds(bar.removeFromRight(116).reduced(3, 3));
        r.removeFromTop(38);
        details.setBounds(r.removeFromBottom(104));
        r.removeFromBottom(10);
        list.setBounds(r);
    }
    void paint(Graphics& g) override {
        auto r = getLocalBounds();
        label(g, r.removeFromTop(40).withTrimmedRight(315), "MIDI events    /    " + String(count)
            + str(" visible    ·    ") + String(session.discarded) + " retired", 18, textColour, true);
        auto header = r.removeFromTop(38).reduced(10, 0);
        for (auto [width, name] : {std::pair{124, "TIME   /   MS"}, {96, "DIRECTION"}, {55, "CH"}, {222, "HEX"}})
            label(g, header.removeFromLeft(width), name, 12, soft, true);
        label(g, header, "DECODED", 12, soft, true);
    }
private:
    int getNumRows() override { return count; }
    const Record* row(int i) const {
        if (i < 0) return nullptr;
        if (paused) return i < int(frozen.size()) ? &frozen[i] : nullptr;
        return i < int(session.log.size()) ? &session.log[i] : nullptr;
    }
    void selectedRowsChanged(int i) override {
        if (auto* item = row(i))
            details.setText(String(item->description) + "\n" + preview(item->bytes, 2048), false);
    }
    void paintListBoxItem(int i, Graphics& g, int width, int height, bool selected) override {
        const auto* item = row(i);
        if (!item) return;
        g.fillAll(selected ? Colour(0xff344a50) : i%2 == 0 ? surface : Colour(0xff191c23));
        auto r = Rect(0,0,width,height).reduced(10,0);
        label(g, r.removeFromLeft(124), String(item->time), 14, soft);
        String direction(item->direction);
        label(g, r.removeFromLeft(96), direction, 13, direction.endsWith("IN") ? mint : orange, true);
        label(g, r.removeFromLeft(55), item->channel ? String(item->channel) : str("—"), 14, soft);
        label(g, r.removeFromLeft(222), preview(item->bytes, 8), 14, purple);
        label(g, r, String(item->description), 14);
    }
};

class Studio final : public Component, private Timer {
    Theme theme;
    TooltipWindow tooltip{this, 700};
    Devices devices;
    Session session;
    Monitor monitor{session};
    Part part = Part::single;
    MenuBrowser menus{session,part};
    ModMap modMap;
    NoteMonitor noteMonitor;
    ToggleButton monitorTone{"Computer note tone"};
    bool testingOnly=false;
    hardware::Panel instrument;
    ComboBox zoom;
    PatchNames names;
    ComboBox bank, programs;
    TextButton loadPatch{"Load"}, backPatch{"Patch -"}, patch{"Patch +"};
    ToggleButton autoRead{"Auto-read patches on USB"};
    bool preferReads=true, customReadPort=false;
    TextButton readPatch{"Read patch"}, fetchNames{"Refresh names"}, lockPatches{"Lock patches"};
    Label patchTitle;
    TextButton importFile{"Import .syx"}, linkFile{"Link to slot"};
    unsigned labelContext = 0, knownBackups = 0;
    TextButton previous{"<"}, next{">"};
    static constexpr int perPage = 12;
    static constexpr int pageCount = (int(controlIds.size())+perPage-1)/perPage;
    int largePage = 0;
    std::vector<int> largeOrder;
    TextButton isolate{"Panel only"};
    bool panelOnly = false;
    bool keyPressed(const KeyPress& key) override {
        if (key==KeyPress::escapeKey && page==0 && instrument.showingMenu()) {
            instrument.closeDisplay();
            sync();
            return true;
        }
        if (key == KeyPress::escapeKey && panelOnly) {
            isolate.onClick();
            return true;
        }
        return false;
    }
    bool detailed() const { return zoom.getSelectedId() == 99; }
    bool selectionVisible() const { return detailed() || !instrument.controlBounds(selected).isEmpty(); }
    bool showingShapes() const { return page==0 && !panelOnly && zoom.getSelectedId()==9; }
    bool comparing=false;
    Shapes shapes;
    std::array<TextButton,7> tabs;
    std::array<std::unique_ptr<ParameterView>, controlIds.size()> controls;
    Rect body, toolbar;
    int page = 0, selected = editorIds[0], frameCounter = 0;
    TimeMs lastScan = 0, lastPaint = 0;
    String notice;
    TimeMs noticeUntil = 0;
    bool simulated = true, simulationOnline = true;
    TextButton baseline{"Set reference"}, restore{"Restore selected"}, move{"Move control"};
    ComboBox target;
    TextButton setA{"Set A"}, setB{"Set B"}, exportPair{"Export pair"}, sample{"Test frame"}, partial{"Partial frame"};
    TextEditor notes, differences;
    ComboBox mode, endpoint, inputs, outputs, global, chA, chB;
    ToggleButton fm{"Summit firmware 2.1 or later"}, arm{"Enable parameter output"};
    TextButton disconnect{"Disconnect"}, refresh{"Rescan"};
    std::unique_ptr<FileChooser> chooser;
    std::future<String> result;
    std::array<std::vector<Component*>,7> groups;
public:
    explicit Studio(bool testing=false)
        : names(testing ? File{} : File::getSpecialLocation(File::userApplicationDataDirectory)
                                       .getChildFile("Summit Studio")) {
        testingOnly=testing;
        setLookAndFeel(&theme);
        setOpaque(true);
        for (int i=0; i<int(tabs.size()); ++i) {
            addAndMakeVisible(tabs[i]);
            tabs[i].setButtonText(StringArray{"Front Panel","MIDI Monitor","Capture","Settings","Menus","Mod Map","Shapes"}[i]);
            tabs[i].onClick = [this,i] { show(i); };
        }
        groups[0] = {&instrument, &zoom, &isolate, &patchTitle, &previous, &next,
                     &bank, &programs, &loadPatch, &backPatch, &readPatch, &lockPatches, &importFile, &linkFile};
        addChildComponent(shapes);
        groups[4]={&menus};
        groups[5]={&modMap};
        modMap.inspect=[this](int index) {
            zoom.setSelectedId(1,sendNotificationSync);
            show(0);
            instrument.openMenu(index<16?"Mod":"FX Mod",index%16);
            noticeUntil=0;
            sync();
        };
        modMap.switchPart=[this]{target.setSelectedId(part==Part::a?2:1,sendNotificationSync);};
        instrument.onMenu=[this](String title) {
            if (title.isNotEmpty()) menus.open(title);
            noticeUntil=0;
            sync();
        };
        instrument.onKey=[this](int key,int velocity) {
            const auto send=[this](Note n){return devices.sendNote(n);};
            session.releaseKey(nowMs(),send);
            if (key>=0 && !session.playKey(part,key,velocity,nowMs(),send))
                message("To play keys, leave file preview and check the selected Summit input, output and channels.");
            updateTone();
            sync();
        };
        patchTitle.setEditable(true,true);
        patchTitle.setFont(font(17,true));
        patchTitle.setColour(Label::textColourId,mint);
        patchTitle.setColour(Label::backgroundColourId,surface);
        patchTitle.setTooltip("Click to edit a local label. Known USB slots retain labels by mode and bank. Clear to reset.");
        patchTitle.onEditorShow = [this] {
            if (auto* field=patchTitle.getCurrentTextEditor()) {
                field->setInputRestrictions(20);
                field->setText(currentName(),false);
                field->selectAll();
            }
        };
        patchTitle.onTextChange = [this] {
            if (session.contextId!=labelContext) return;
            auto label=patchTitle.getText().trim().substring(0,20);
            if (auto slot=session.displayedSlot(); !simulated && slot) {
                if (!names.label(session.routing.multi,*slot,label))
                    message("Could not save the local label to disk.");
                refreshPrograms();
            } else {
                session.patchName=label.toStdString();
                if (simulated) refreshPrograms();
                if (!simulated) message("Bank unavailable. This label lasts until the next patch change.");
            }
            sync();
        };
        instrument.onName=[this]{ if (patchTitle.isEnabled()) patchTitle.showEditor(); };
        instrument.onValue=[this](const MouseEvent& e,bool drag) {
            for (auto& c:controls) if (c->id==selected && c->isVisible()) {
                if (drag) c->mouseDrag(e);
                else c->mouseDown(e);
                break;
            }
        };
        for (auto& item:hardware::panelItems) if (item.id>=0) largeOrder.push_back(item.id);
        previous.onClick=[this]{largePage=(largePage+pageCount-1)%pageCount; resized(); sync();};
        next.onClick=[this]{largePage=(largePage+1)%pageCount; resized(); sync();};
        isolate.onClick=[this] {
            panelOnly=!panelOnly;
            isolate.setButtonText(panelOnly?"Show tools":"Panel only");
            if (panelOnly) zoom.setSelectedId(1,dontSendNotification);
            for (auto& t : tabs) t.setVisible(!panelOnly);
            for (auto* item : std::initializer_list<Component*>{&zoom,&baseline,&restore})
                item->setVisible(!panelOnly);
            noticeUntil=0;
            resized();
            sync();
        };
        for (int i=0;i<int(std::size(hardware::views));++i) zoom.addItem(hardware::views[i].name,i+1);
        zoom.addSeparator();
        zoom.addItem("Large controls",99);
        zoom.setSelectedId(1,dontSendNotification);
        zoom.onChange=[this] {
            releasePerformance();
            if (detailed()) largePage=int(std::find(largeOrder.begin(),largeOrder.end(),selected)-largeOrder.begin())/perPage;
            noticeUntil=0;
            resized();
            sync();
        };
        instrument.onEdit=[this](int id,int raw) {
            if (id<0) return;
            if (id==findParameter("mod_matrix_selection") && !session.armed) return;
            auto& param=registry[id];
            if (!session.canEdit(part,id)) {
                message(session.previewing() ? "File preview is read only." :
                    "To change this setting, enable parameter output in Settings. Check the selected MIDI ports.");
                return;
            }
            const auto current=session.displayValue(part,param.id);
            if (raw<0) {
                if (param.id=="voice_keyboard_octave")
                    raw=jlimit(param.low,param.high,current.value_or(64)+(raw==-2?-1:1));
                else raw=current && *current<param.high ? *current+1 : param.low;
            }
            if (session.edit(part,id,raw,nowMs())) {
                if (param.id.starts_with("oscillator_") && param.id.ends_with("_wave") && raw==4)
                    instrument.openMenu("Osc",2+2*(param.id[11]-'1'));
                if (!simulated) message(str(param.label)+"   /   "+valueText(param,raw)+"   /   Unconfirmed MIDI edit");
                else noticeUntil=0;
            }
            sync();
        };
        instrument.onLocal=[this](LocalPanel key) {
            if (session.cycleLocal(part,key)) message("Local preview only. The Summit MIDI chart has no verified control for this setting.");
            else message("This setting is unavailable in the current session.");
            sync();
        };
        instrument.onGesture=[this](Gesture kind,int value) {
            if (!session.perform(part,kind,value,nowMs(),[this](Performance p){return devices.perform(p);}))
                message("Performance control unavailable. Leave preview and check the selected Summit input and output.");
            else if (value && (kind==Gesture::animate1 || kind==Gesture::animate2)) {
                const auto lamps=session.indicators(part);
                if (lamps.assignmentsKnown && !lamps.assignments[kind==Gesture::animate2])
                    message("This patch has no active route for this pad. Check Animate in Mod Map.");
            }
            updateTone();
            sync();
        };
        instrument.onStep=[this](int step) {
            const auto& p=registry[selected];
            auto v=session.displayValue(part,p.id);
            instrument.onEdit(selected,jlimit(p.low,p.high,v.value_or(p.low)+step));
        };
        instrument.onSimMode=[this](bool multi,int layout) {
            if (!simulated) return;
            mode.setSelectedId(multi?2:1,sendNotificationSync);
            if (multi && layout>=0) session.simulatedLayout=layout;
            sync();
        };
        instrument.onCompare=[this](bool down) {
            comparing=down;
            instrument.setCompare(down);
            if (down) message("Comparing the panel with your reference. Release Compare to return.");
            else noticeUntil=0;
            sync();
        };
        shapes.onEdit=[this](int id,int value) {
            if (id==findParameter("local_filter_frequency") || id==findParameter("filter_resonance")) selected=id;
            instrument.onEdit(id,value);
        };
        instrument.onLfo=[this] {
            session.switchLfo(part);
            message(session.showingLfo4(part) ? "Rate shows LFO 4." : "Rate shows LFO 3.");
            sync();
        };
        instrument.onZoom=[this](int z){zoom.setSelectedId(z+1,sendNotificationSync);};
        instrument.onInfo=[this](String info){message(info);};
        instrument.onPart=[this](Part p){target.setSelectedId(p==Part::a ? 1:2,sendNotificationSync);};
        for (size_t i=0; i<controls.size(); ++i) {
            int id = controlIds[i];
            auto& c = controls[i];
            c = std::make_unique<ParameterView>(id, registry[id].localOnly() ? purple : mint);
            c->drawCompact = [this](Graphics& g,const Component& view,int index,const State& state,bool focus) {
                instrument.drawEditor(g,view,index,state,focus);
            };
            c->select = [this,id] { instrument.closeDisplay(); noticeUntil=0; selected = id; sync(); };
            c->change = [this,id](int raw) {
                if (!session.canEdit(part,id)) message("Output locked. Check the port, channel and firmware in Settings.");
                else session.edit(part,id,raw,nowMs());
                sync();
            };
            c->restore = [this,id] { selected = id; restoreOne(); };
            groups[0].push_back(c.get());
        }
        for (Component* c : std::initializer_list<Component*>{&baseline,&restore,&move,&patch,&target}) groups[0].push_back(c);
        groups[1] = {&monitor};
        groups[2] = {&setA,&setB,&exportPair,&sample,&partial,&notes,&differences};
        groups[3] = {&mode,&endpoint,&inputs,&outputs,&global,&chA,&chB,&fm,&arm,&disconnect,&refresh,&autoRead,&fetchNames,&monitorTone};
        for (auto& group : groups)
            for (auto* c : group) addChildComponent(c);
        baseline.onClick = [this] {
            session.baseline(part);
            message("Reference updated for known values in this part. Pending edits were skipped.");
            sync();
        };
        restore.onClick = [this] { restoreOne(); };
        target.addItemList({"Part A","Part B"},1);
        target.setSelectedId(1, dontSendNotification);
        target.onChange = [this] {
            releasePerformance();
            if (session.routing.multi) part = target.getSelectedId() == 1 ? Part::a : Part::b;
            sync();
        };
        move.onClick = [this] {
            const auto& p = registry[selected];
            const int live = session.get(part,selected).value().value_or(p.low);
            session.simulateMove(part, selected, p.low + (live - p.low + 17) % (p.high - p.low + 1), nowMs());
            sync();
        };
        preparePatches();
        monitor.exportNow = [this] { chooseExport(false); };
        prepareCapture();
        prepareSettings();
        configure();
        auto desktop = Desktop::getInstance().getDisplays().getPrimaryDisplay();
        const auto width = desktop ? jlimit(980,1560,desktop->userArea.getWidth()-64) : 1280;
        setSize(width,jmax(660,roundToInt(width*.32f)+295));
        show(0);
        startTimerHz(60);
    }
    ~Studio() override {
        stopTimer();
        releasePerformance();
        instrument.onKey={};
        noteMonitor.close();
        devices.close();
        setLookAndFeel(nullptr);
    }
    void releasePerformance() {
        instrument.releaseControls();
        instrument.cancelHold();
        session.releasePerformance(nowMs(),[this](Performance p){return devices.perform(p);});
    }
    void show(int index) {
        if (index!=page || showingShapes()) releasePerformance();
        if (index==6) {
            zoom.setSelectedId(9,dontSendNotification);
            index=0;
        } else if (index==0 && zoom.getSelectedId()==9) zoom.setSelectedId(1,dontSendNotification);
        page = index;
        for (int i=0; i<int(tabs.size()); ++i) {
            tabs[i].setToggleState(i == page, dontSendNotification);
            for (auto* c : groups[i]) c->setVisible(i == page);
        }
        if (page == 1) monitor.update();
        resized();
        sync();
    }
    void paint(Graphics&) override;
    void resized() override;
    bool smoke(const File&);
private:
    void message(const String& s) { notice = s; noticeUntil = nowMs()+5000; repaint(); }
    void restoreOne() {
        if (!session.restore(part,selected,nowMs())) message("No restorable difference, or output is locked.");
        sync();
    }
    void updateTone() {
        if (testingOnly || (!simulated && !monitorTone.getToggleState())) return;
        auto error=noteMonitor.update(session.keys(),session.wheelPositions(part));
        if (error.isNotEmpty()) message("Computer audio unavailable. "+error);
    }
    void preparePatches();
    void chooseBackup();
    void refreshPrograms();
    PatchSlot destination() const { return {bank.getSelectedId(),programs.getSelectedId()-1}; }
    void choosePatch(PatchSlot);
    void sendPatch(PatchSlot);
    String currentName() const;
    String patchPosition() const;
    String patchText() const;
    void prepareCapture();
    void prepareSettings();
    void chooseExport(bool pair);
    void refreshDevices(bool force);
    void configure();
    void sync();
    void timerCallback() override;
};

void Studio::preparePatches() {
    importFile.setTooltip("Open a current Single, Single bank or current Multi file in the matching mode. No MIDI output.");
    importFile.onClick=[this]{chooseBackup();};
    linkFile.setTooltip("Use this file for the selected bank and program until you disconnect. Sends nothing.");
    linkFile.onClick=[this] {
        const auto slot=destination();
        if (session.linkPreview(slot)) {
            message("Linked this preview to "+str(slot.code())+" for this session. Select that slot on Summit or click Load.");
            sync();
        }
    };
    bank.addItemList({"Bank A","Bank B","Bank C","Bank D"},1);
    bank.setSelectedId(1,dontSendNotification);
    bank.onChange=[this]{refreshPrograms();};
    programs.setTooltip("Choose a destination, then press Load. The title shows the current patch.");
    loadPatch.onClick=[this]{choosePatch(destination());};
    instrument.onPatch=[this](int direction) {
        choosePatch(session.displayedSlot().value_or(destination()).step(direction));
    };
    backPatch.onClick=[this]{instrument.onPatch(-1);};
    patch.onClick=[this]{instrument.onPatch(1);};
    lockPatches.onClick=[this]{session.enablePatches(false); sync();};
    readPatch.setTooltip("Request the current patch from the selected MIDI ports. No edits or patch writes.");
    readPatch.onClick=[this] {
        if (session.requestCurrent(nowMs())) noticeUntil=0;
        sync();
    };
    fetchNames.setTooltip("Factory names load automatically. Click to check Novation for an updated list.");
    fetchNames.onClick=[this] {
        names.fetch();
        sync();
    };
}

void Studio::chooseBackup() {
    releasePerformance();
    chooser=std::make_unique<FileChooser>("Open a Summit patch or Single bank backup",File{},"*.syx;*.sysex");
    chooser->launchAsync(FileBrowserComponent::openMode | FileBrowserComponent::canSelectFiles,
        [safe=Component::SafePointer<Studio>(this),context=session.contextId](const FileChooser& dialog) {
            if (!safe || safe->session.contextId!=context) return;
            const auto file=dialog.getResult();
            if (file==File{}) return;
            MemoryBlock data;
            if (file.getSize()>int64(512*SinglePatch::size) || !file.loadFileAsData(data)) {
                safe->message("Cannot read this file. Choose up to four Single banks.");
                return;
            }
            auto& s=safe->session;
            auto bytes=std::span<const Byte>(static_cast<const Byte*>(data.getData()),data.getSize());
            if (s.routing.multi) {
                safe->message(s.importMulti(bytes) ?
                    "Multi file preview. Select A or B to inspect each part. Change patches to resume MIDI." :
                    "No changes. Multi mode expects one complete Mcurrent export.");
                safe->sync();
                return;
            }
            const int count=s.importSingles(bytes);
            if (!count) safe->message("No changes. Expected a complete Summit Single .syx patch or bank in Single mode.");
            else if (s.previewing()) safe->message("File preview. Choose its destination and click Link to use it on future changes in this session.");
            else safe->message(String(count)+" Single backup(s) loaded for this session. "+(s.activeSingle() ?
                "Blue values come from the backup." : "Select a matching patch on Summit or with Load."));
            safe->sync();
        });
}

void Studio::refreshPrograms() {
    int selectedId=jmax(1,programs.getSelectedId());
    programs.clear(dontSendNotification);
    for (int i=0;i<128;++i) {
        auto entry=String(i).paddedLeft('0',3);
        const PatchSlot slot{bank.getSelectedId(),i};
        auto name=simulated ? str(Session::simulatedName(slot)) : names.lookup(session.routing.multi,slot);
        if (simulated && session.displayedSlot()==slot && !session.patchName.empty())
            name=str(session.patchName);
        if (!simulated && !names.custom(session.routing.multi,slot)) {
            if (session.observedSlot==slot && session.hasCurrent()) name=currentName();
            else if (const auto* saved=session.savedSingle(slot)) name=str(saved->name);
        }
        if (name.isNotEmpty()) entry+="   "+name;
        programs.addItem(entry,i+1);
    }
    programs.setSelectedId(selectedId,dontSendNotification);
}

String Studio::currentName() const {
    if (simulated || !session.patchName.empty()) return str(session.patchName);
    const auto slot=session.displayedSlot();
    if (slot && names.custom(session.routing.multi,*slot)) return names.lookup(session.routing.multi,*slot);
    if (const auto* patch=session.activeMulti()) return str(patch->name);
    if (const auto* backup=session.activeSingle()) return str(backup->name);
    return slot ? names.lookup(session.routing.multi,*slot) : String{};
}

String Studio::patchPosition() const {
    if (auto slot=session.displayedSlot()) {
        auto code=str(slot->code());
        if (simulated) return "SIM "+code;
        auto source=names.custom(session.routing.multi,*slot) ? " Local" :
                      session.hasCurrent() ? " Summit" : session.activeSingle() ? " Backup" : " Factory";
        return (session.sentSlot ? "Sent " : "IN ")+code+source;
    }
    if (session.previewing()) return "File preview";
    if (session.hasCurrent() && !session.program) return session.routing.multi ? "Current Multi" : "Current Single";
    if (session.program) {
        const auto ch=session.programChannel;
        return String(ch==session.routing.global ? "Program " : ch==session.routing.a ? "Part A " : "Part B ")
            +String(*session.program).paddedLeft('0',3);
    }
    return "No program";
}

String Studio::patchText() const {
    auto name=currentName();
    if (name.isNotEmpty()) return name;
    if (auto slot=session.displayedSlot())
        return String(session.routing.multi ? "Multi " : "Single ")+str(slot->code());
    return session.program ? patchPosition() : String("Choose a patch");
}

void Studio::choosePatch(PatchSlot slot) {
    if (session.patchPending() || !slot.valid()) return;
    if (!session.connected || (!simulated && (!devices.inputOpen() || !devices.outputOpen()))) {
        message("Choose the Summit MIDI input and output in Settings.");
        return;
    }
    if (!session.routing.valid()) { message("Check the MIDI channels in Settings."); return; }
    if (simulated) return sendPatch(slot);
    bool edits=false;
    for (auto p : {Part::single,Part::a,Part::b})
        for (int id=0;id<int(registry.size());++id) {
            if (!registry[id].editable() || registry[id].id=="mod_matrix_selection") continue;
            const auto& state=session.get(p,id);
            edits |= state.modified() || state.pending || state.local || state.lastEdit>=0;
        }
    if (session.patchOutput() && session.displayedSlot() && !edits) return sendPatch(slot);
    const auto title=String("Load ")+(session.routing.multi ? "Multi " : "Single ")+str(slot.code())+"?";
    AlertWindow::showOkCancelBox(MessageBoxIconType::WarningIcon,title,
        "Output "+outputs.getText()+"   /   Global channel "+String(session.routing.global)
        +"\n\nMatch the mode on Summit and set Bank/Patch to Rec+Tran. Switching patches can discard unsaved edits."
         "\n\nLoad enables further patch changes until you lock patches or change the connection or routing.",
        "Load", "Cancel", this, ModalCallbackFunction::create(
            [safe=Component::SafePointer<Studio>(this),context=session.contextId,slot](int ok){
                if (ok && safe && safe->session.contextId==context && !safe->simulated
                    && safe->devices.inputOpen() && safe->devices.outputOpen())
                    safe->sendPatch(slot);
            }));
}

void Studio::sendPatch(PatchSlot slot) {
    releasePerformance();
    const bool enabled=session.patchOutput();
    if (!simulated) session.enablePatches(true);
    if (!session.requestPatch(slot,nowMs())) {
        session.enablePatches(enabled);
        message("Patch was not queued. Wait for MIDI to settle and try again.");
    } else noticeUntil=0;
    sync();
}

void Studio::prepareCapture() {
    differences.setMultiLine(true);
    differences.setReadOnly(true);
    differences.setFont(Font(FontOptions(Font::getDefaultMonospacedFontName(), 15.f, Font::plain)));
    notes.setTextToShowWhenEmpty("Firmware, mode, bank, patch, part, control and displayed values before / after", soft);
    setA.onClick = [this] {
        if (session.capture.setA()) differences.setText("A is pinned. Change one parameter, send the dump again and choose Set B.");
        else message("A fresh complete frame is required.");
        sync();
    };
    setB.onClick = [this] {
        if (session.capture.setB()) differences.setText(String(session.capture.diff(150)), false);
        else message("Set A first, then receive a fresh complete frame.");
        sync();
    };
    sample.onClick = [this] {
        if (simulated && simulationOnline) {
            // Educational/non-commercial ID. This local test frame never reaches a MIDI port.
            session.receive(Bytes{0xf0, 0x7d, 0x01, Byte(++frameCounter%128), 0xf7}, nowMs());
            message("Synthetic frame generated locally. No Summit format is implied.");
            sync();
        }
    };
    partial.onClick = [this] {
        if (simulated && simulationOnline) {
            session.partial(3,nowMs());
            message("Incomplete frame simulated. See the timeout in MIDI Monitor after two seconds.");
        }
    };
    exportPair.onClick = [this] { chooseExport(true); };
}

void Studio::chooseExport(bool pair) {
    if (result.valid()) { message("An export is in progress."); return; }
    chooser = std::make_unique<FileChooser>("Choose the parent folder for the new export",
        File::getSpecialLocation(File::userDocumentsDirectory));
    chooser->launchAsync(FileBrowserComponent::openMode | FileBrowserComponent::canSelectDirectories,
                         [safe=Component::SafePointer<Studio>(this),pair](const FileChooser& fc) {
        const auto dir = fc.getResult();
        if (!safe || !dir.isDirectory()) return;
        auto& ui = *safe.getComponent();
        const auto tag = "Summit-" + Time::getCurrentTime().formatted("%Y%m%d-%H%M%S");
        auto file = dir.getNonexistentChildFile(tag, pair ? "" : ".tsv", true);
        auto meta = String("Summit Studio 0.6.0\n") + (ui.simulated ? "SIMULATION ONLY" : "MIDI input / opaque SysEx")
            + "\nCaptured via " + ui.inputs.getText() + "\n" + ui.mode.getText() + " / Global "
            + ui.global.getText() + " / A " + ui.chA.getText() + " / B " + ui.chB.getText()
            + "\nExport " + Time::getCurrentTime().toISO8601(true) + "\n" + ui.notes.getText() + "\n";
        ui.result = std::async(std::launch::async, [file, pair, meta, snapshot=ui.session]() -> String {
            if (pair) {
               #if JUCE_WINDOWS
                const std::filesystem::path path(file.getFullPathName().toWideCharPointer());
               #else
                const std::filesystem::path path(file.getFullPathName().toStdString());
               #endif
                auto error = snapshot.capture.exportPair(path, meta.toStdString());
                if (!error.empty()) return String(error);
            } else {
                auto out = snapshot.exportLog();
                if (file.exists() || !file.appendData(out.data(), out.size())) return "Could not export the MIDI log.";
            }
            return "Saved " + file.getFullPathName();
        });
    });
}

void Studio::prepareSettings() {
    endpoint.addItemList({"Offline simulator", "USB MIDI"},1);
    mode.addItemList({"Single","Multi"},1);
    endpoint.setSelectedId(1, dontSendNotification);
    mode.setSelectedId(1, dontSendNotification);
    for (auto* box : {&global,&chA,&chB}) {
        for (int i=1;i<=16;++i) box->addItem(String(i),i);
        box->setSelectedId(box==&global ? 1 : box==&chA ? 2 : 3, dontSendNotification);
        box->onChange = [this] { configure(); };
    }
    mode.onChange = [this] { configure(); };
    monitorTone.setTooltip("Optional local sine tone for incoming and clicked notes. Use the Summit outputs for its actual sound.");
    monitorTone.onClick=[this] {
        if (!monitorTone.getToggleState()) noteMonitor.close();
        else updateTone();
    };
    autoRead.setTooltip("Read on USB connection and patch change. Verify the destination before enabling this for other port names.");
    autoRead.onClick=[this] {
        preferReads=autoRead.getToggleState();
        customReadPort=preferReads && !simulated && devices.inputOpen() && devices.outputOpen();
        session.enableAutoRead(preferReads && devices.outputOpen(),nowMs());
        sync();
    };
    fm.onClick = [this] {
        session.enable(false);
        session.firmware21 = fm.getToggleState();
        sync();
    };
    endpoint.onChange = [this] {
        releasePerformance();
        simulated = endpoint.getSelectedId() == 1;
        fm.setToggleState(false, dontSendNotification);
        if (simulated) { devices.close(); configure(); }
        else refreshDevices(true);
    };
    auto selectPort = [this] {
        if (simulated) return;
        const auto id = [](const auto& array, int i) -> String {
            return i >= 0 && i < array.size() ? array[i].identifier : String{};
        };
        releasePerformance();
        customReadPort=false;
        devices.select(id(devices.inputs,inputs.getSelectedId()-2), id(devices.outputs,outputs.getSelectedId()-2));
        fm.setToggleState(false, dontSendNotification);
        configure();
    };
    inputs.onChange = selectPort;
    outputs.onChange = selectPort;
    refresh.onClick = [this] { refreshDevices(true); };
    arm.onClick = [this] {
        session.enable(!simulated && devices.inputOpen() && devices.outputOpen() && arm.getToggleState());
        sync();
    };
    disconnect.onClick = [this] { simulationOnline = !simulationOnline; configure(); };
}

void Studio::refreshDevices(bool force) {
    lastScan = nowMs();
    if (simulated) return;
    const bool changed = devices.scan();
    if (!changed && !force) return;
    if (changed) {
        customReadPort=false;
        fm.setToggleState(false, dontSendNotification);
    }
    auto load = [](ComboBox& box, const auto& endpoints, String id) {
        box.clear(dontSendNotification);
        box.addItem(id.isEmpty() ? "None" : "None / unavailable",1);
        int selectedId = 1;
        for (int i=0; i<endpoints.size(); ++i) {
            box.addItem(endpoints[i].name + "   [" + endpoints[i].identifier + "]",i+2);
            if (endpoints[i].identifier == id) selectedId = i+2;
        }
        box.setSelectedId(selectedId, dontSendNotification);
    };
    load(inputs, devices.inputs, devices.inputId);
    load(outputs, devices.outputs, devices.outputId);
    if (changed || session.simulated) configure();
}

void Studio::configure() {
    releasePerformance();
    noteMonitor.close();
    if (!simulated) devices.discardQueued();
    Routing routing{mode.getSelectedId()==2, global.getSelectedId(), chA.getSelectedId(), chB.getSelectedId()};
    part = !routing.multi ? Part::single : target.getSelectedId() == 1 ? Part::a : Part::b;
    session.configure(routing, simulated, simulated ? simulationOnline : devices.inputOpen(),
                      fm.getToggleState(), nowMs());
    const bool permitted=preferReads && (simulated || devices.summitPair() || customReadPort);
    autoRead.setToggleState(permitted,dontSendNotification);
    session.enableAutoRead(permitted && devices.outputOpen(),nowMs());
    differences.setText("Waiting for complete frames. Only the latest incoming frame can be pinned.", false);
    notes.clear();
    sync();
}

void Studio::sync() {
    const bool online = session.connected;
    const bool valid = session.routing.valid();
    if (knownBackups!=session.backupRevision) {
        knownBackups=session.backupRevision;
        if (labelContext==session.contextId) refreshPrograms();
    }
    if (labelContext!=session.contextId) {
        patchTitle.hideEditor(true);
        labelContext=session.contextId;
        const auto slot=session.displayedSlot();
        const auto candidate=session.previewing() ? std::optional<PatchSlot>(destination()) : slot;
        bank.setSelectedId(candidate ? candidate->bank : 1,dontSendNotification);
        refreshPrograms();
        const auto number=candidate ? candidate->number : session.programChannel==session.routing.global ? session.program.value_or(0) : 0;
        programs.setSelectedId(number+1,dontSendNotification);
    }
    const bool browser=page==0 && !panelOnly;
    tabs[0].setToggleState(page==0 && !showingShapes(),dontSendNotification);
    tabs[6].setToggleState(showingShapes(),dontSendNotification);
    shapes.setVisible(showingShapes());
    if (showingShapes()) shapes.update(session,part);
    for (auto* c : std::initializer_list<Component*>{&bank,&programs,&loadPatch,&backPatch,&patch}) {
        c->setVisible(browser);
        c->setEnabled(!session.patchPending());
    }
    importFile.setVisible(browser && !simulated);
    importFile.setEnabled(!session.patchPending());
    lockPatches.setVisible(browser && !simulated && session.patchOutput());
    readPatch.setVisible(browser && !simulated && !session.previewing());
    readPatch.setEnabled(online && devices.outputOpen() && valid && !session.patchPending() && !session.readPending());
    const bool retry=session.readStatus()==PatchRead::timedOut || session.readStatus()==PatchRead::failed;
    readPatch.setButtonText(session.readPending() ? "Reading..." : retry ? "Retry read" : "Read patch");
    fetchNames.setVisible(page==3 && !simulated);
    autoRead.setEnabled(simulated || (devices.inputOpen() && devices.outputOpen()));
    linkFile.setVisible(browser && session.previewing() && !session.routing.multi);
    if (session.previewing()) linkFile.setButtonText("Link "+str(destination().code()));
    fetchNames.setEnabled(!names.loading());
    fetchNames.setButtonText(names.loading() ? "Refreshing..." : "Refresh names");
    patchTitle.setEnabled(online && valid && !session.patchPending() && !session.previewing());
    patchTitle.setColour(Label::textColourId,simulated ? mint : purple);
    if (!patchTitle.isBeingEdited())
        patchTitle.setText(patchText(),dontSendNotification);
    previous.setVisible(page==0 && detailed());
    next.setVisible(page==0 && detailed());
    target.setVisible(page==0 && !panelOnly && session.routing.multi);
    move.setVisible(page==0 && !panelOnly && !showingShapes() && simulated);
    move.setEnabled(online && valid && selectionVisible());
    baseline.setEnabled(online && valid);
    const auto& s = session.get(part,selected);
    restore.setEnabled(selectionVisible() && session.canEdit(part,selected) && s.reference && (s.modified() || s.pending));
    if (page == 0) {
        if (!detailed()) instrument.setDisplay(session,part,selected,patchText(),patchPosition());
        for (auto& c : controls) {
            auto state=session.get(part,c->id);
            if (comparing && state.reference) {
                state.local=state.reference;
                state.pending.reset();
            }
            c->update(state,!comparing && session.canEdit(part,c->id),selected==c->id);
        }
    }
    if (page==5) modMap.update(session,part,patchText());
    if (page==4) menus.update(patchText(),simulated ? "Sim" : session.hasCurrent() ? "Summit" : session.previewing() || session.activeSingle() ? "Backup" :
        session.sentSlot ? "Sent" : session.observedSlot ? "IN" : "Local");
    sample.setVisible(page==2 && simulated);
    partial.setVisible(page==2 && simulated);
    sample.setEnabled(online);
    partial.setEnabled(online);
    exportPair.setEnabled(!session.capture.b().empty());
    chA.setEnabled(session.routing.multi);
    chB.setEnabled(session.routing.multi);
    inputs.setEnabled(!simulated);
    outputs.setEnabled(!simulated);
    fm.setEnabled(!simulated);
    arm.setEnabled(!simulated && online && devices.outputOpen() && valid && !session.patchPending() && !session.previewing());
    arm.setToggleState(!simulated && session.armed,dontSendNotification);
    disconnect.setButtonText(simulationOnline ? "Disconnect" : "Reconnect");
    disconnect.setVisible(page==3 && simulated);
    refresh.setVisible(page==3 && !simulated);
    monitorTone.setVisible(page==3 && !simulated);
    repaint();
}

void Studio::timerCallback() {
    const auto now = nowMs();
    if (!simulated) {
        const bool pending=session.patchPending();
        if (now - lastScan > 1250) refreshDevices(false);
        const auto contextBeforeInput=session.contextId;
        const auto dropped = devices.takeDropped();
        if (dropped > 0) session.loss(dropped,now);
        bool backlog = true;
        for (int n=0;n<128;++n) {
            auto packet = devices.pop();
            if (!packet) { backlog = false; break; }
            if (dropped) continue;
            if (packet->partial) session.partial(packet->partial,packet->time);
            else session.receive(packet->bytes, packet->time);
        }
        // Only neutralize gestures the app actually started on the old sound.
        if (contextBeforeInput!=session.contextId) releasePerformance();
        if (!backlog) {
            session.tick(now,[this](const CC& cc){ return devices.send(cc); },
                            [this](const ProgramChange& pc){ return devices.sendProgram(pc); },
                            [this](BufferMode buffer){ return devices.readCurrent(buffer); });
        }
        if (pending && !session.patchPending() && !session.patchOutput())
            message("Patch change interrupted. Check MIDI Monitor and the Summit display.");
    } else session.tick(now,{});
    if (!testingOnly && !Process::isForegroundProcess()) releasePerformance();
    updateTone();
    if (auto status=names.poll(); status.isNotEmpty()) {
        message(status);
        refreshPrograms();
    }
    if (result.valid() && result.wait_for(std::chrono::seconds(0)) == std::future_status::ready) {
        try { message(result.get()); }
        catch (const std::exception& e) { message(String("Export failed. ") + e.what()); }
    }
    if (now - lastPaint >= 65) {
        lastPaint = now;
        if (page == 1) monitor.update();
        sync();
    }
}

void Studio::resized() {
    auto r = getLocalBounds().reduced(24,0);
    auto top = r.removeFromTop(74);
    top.removeFromLeft(getWidth()<1110?136:205);
    const int widths[]{90,101,72,74,62,79,68};
    for (int index:{0,6,5,4,1,2,3}) {
        const int w=widths[index]+jlimit(0,23,(getWidth()-1110)/7);
        tabs[index].setBounds(top.removeFromLeft(w).reduced(3,19));
    }
    r.removeFromBottom(52);
    body = r.withTrimmedTop(12);
    toolbar = r.removeFromTop(62).reduced(0,13);
    auto actions = toolbar;
    auto place = [&](Component& c, int width) {
        c.setBounds(actions.removeFromRight(width));
        actions.removeFromRight(9);
    };
    place(restore,141);
    place(baseline,126);
    place(target,106);
    isolate.setBounds(getWidth()-125,panelOnly?getHeight()-42:19,101,panelOnly?30:36);
    zoom.setBounds(toolbar.withWidth(157));
    patchTitle.setBounds(panelOnly ? Rect(21,getHeight()-42,182,30) : toolbar.withTrimmedLeft(170).withWidth(182));
    auto strip=r.removeFromTop(42).withHeight(32);
    auto leftButton=[&](Component& c, int width) {
        c.setBounds(strip.removeFromLeft(width));
        strip.removeFromLeft(8);
    };
    leftButton(backPatch,82);
    leftButton(bank,100);
    leftButton(programs,jmin(295,getWidth()-755));
    leftButton(loadPatch,72);
    leftButton(patch,82);
    readPatch.setBounds(strip.removeFromRight(117));
    linkFile.setBounds(readPatch.getBounds());
    strip.removeFromRight(6);
    importFile.setBounds(strip.removeFromRight(97));
    strip.removeFromRight(6);
    lockPatches.setBounds(strip.removeFromRight(104));
    instrument.setVisible(page==0 && !detailed());
    for (auto& c:controls) c->setCompact(!detailed());
    if (!detailed()) {
        auto frame=panelOnly ? getLocalBounds().reduced(17,0).withTrimmedBottom(48)
                               : r.withTrimmedBottom(86);
        if (showingShapes()) {
            const int h=jmin(roundToInt((r.getWidth()+14)*.174f)+10,r.getHeight()-246);
            frame=r.withHeight(h);
            shapes.setBounds(r.withTrimmedTop(h+5));
        }
        instrument.setBounds(frame.expanded(12,0));
        instrument.setView(zoom.getSelectedId()-1);
        for (auto& c:controls) {
            auto bounds=instrument.controlBounds(c->id);
            c->setVisible(page==0 && !bounds.isEmpty());
            c->setBounds(bounds);
        }
        if (!selectionVisible()) {
            for (auto& c:controls)
                if (!c->getBounds().isEmpty()) { selected=c->id; break; }
        }
        auto actionBar=r.removeFromBottom(86).reduced(0,10).removeFromBottom(31);
        move.setBounds(actionBar.removeFromRight(110));
    } else {
        auto bar=r.removeFromBottom(48).reduced(0,8);
        previous.setBounds(bar.removeFromLeft(39));
        bar.removeFromLeft(86);
        next.setBounds(bar.removeFromLeft(39));
        move.setBounds(bar.removeFromRight(110));
        const int first=largePage*perPage;
        bool found=false;
        for (auto& c:controls) {
            const int slot=int(std::find(largeOrder.begin(),largeOrder.end(),c->id)-largeOrder.begin())-first;
            const bool visible=slot>=0 && slot<perPage;
            c->setVisible(page==0 && visible);
            if (!visible) continue;
            found |= c->id==selected;
            const int w=r.getWidth()/6, h=r.getHeight()/2;
            c->setBounds(r.getX()+w*(slot%6),r.getY()+h*(slot/6),w,h);
        }
        if (!found) selected=largeOrder[first];
    }
    monitor.setBounds(body);
    menus.setBounds(body);
    modMap.setBounds(body);
    auto area = body.reduced(20, 0);
    area.removeFromTop(125);
    auto row = area.removeFromTop(35);
    for (auto* button : {&setA,&setB,&exportPair,&sample,&partial})
        button->setBounds(row.removeFromLeft(button==&setA || button==&setB ? 90 : 131).withTrimmedRight(8));
    area.removeFromTop(14);
    notes.setBounds(area.removeFromTop(34));
    area.removeFromTop(52);
    differences.setBounds(area.withTrimmedBottom(20));

    area = body.reduced(24,0);
    auto right = area.removeFromRight(area.getWidth()/2 - 31);
    area.removeFromRight(62);
    auto field = [](Rect rect, int y) { return rect.withY(rect.getY()+y).withHeight(36); };
    endpoint.setBounds(field(area, 83).withTrimmedRight(134));
    disconnect.setBounds(field(area,83).removeFromRight(124));
    refresh.setBounds(disconnect.getBounds());
    inputs.setBounds(field(area,163));
    outputs.setBounds(field(area,243));
    autoRead.setBounds(field(area,291));
    fetchNames.setBounds(field(area,453).withWidth(138));
    monitorTone.setBounds(field(area,453).withTrimmedLeft(154));
    mode.setBounds(field(right,83));
    global.setBounds(field(right,163));
    chA.setBounds(field(right,243).withWidth(right.getWidth()/2-6));
    chB.setBounds(field(right,243).withTrimmedLeft(right.getWidth()/2+6));
    fm.setBounds(field(right,304));
    arm.setBounds(field(right,345));
}

void Studio::paint(Graphics& g) {
    g.fillAll(background);
    if (!panelOnly) {
        g.setColour(edge);
        g.fillRect(24,73,getWidth()-48,1);
        Path summitMark;
        summitMark.startNewSubPath(25,46);
        summitMark.lineTo(38,24);
        summitMark.lineTo(51,46);
        summitMark.lineTo(40,46);
        summitMark.lineTo(52,24);
        summitMark.lineTo(65,46);
        g.setColour(mint);
        g.strokePath(summitMark, PathStrokeType(2.5f,PathStrokeType::curved,PathStrokeType::rounded));
        label(g,{77,15,getWidth()<1110?80:154,42},getWidth()<1110?"Summit":"Summit Studio",22,textColour,true);
    }
    const auto& route = session.routing;
    const bool online = session.connected;
    auto status = !route.valid() ? "Check channels" : simulated ?
        (online ? "Simulator" : "Simulator offline") :
        (!online ? "Input offline" : session.armed ? "Output enabled" : session.patchOutput() ? "Patch output" :
         session.readPending() ? "Reading..." : session.autoReading() ? "Auto-read" : devices.outputOpen() && !session.previewing() ? "Keys ready" : "Listening only");
    const int statusY=panelOnly ? getHeight()-44 : 20;
    auto statusBox = Rect(getWidth()-(page==0?264:194),statusY,136,34);
    g.setColour(online && route.valid() ? simulated ? purple : mint : orange);
    g.fillEllipse(float(statusBox.getX()),float(statusY+13),8.f,8.f);
    label(g,statusBox.withTrimmedLeft(17),status,15,soft,true);
    const auto& p = registry[selected];
    const auto& state = session.get(part,selected);
    const auto routeName = String(route.multi ? part == Part::a ? "Multi A" : "Multi B" : "Single")
        + str("   ·   Ch ") + (route.channel(part) ? String(route.channel(part)) : str("—"));
    const auto program = patchPosition();
    int changes=0, pending=0;
    for (int id=0;id<int(registry.size());++id) {
        if (!registry[id].editable() || registry[id].id=="mod_matrix_selection") continue;
        changes += session.get(part,id).modified() ? 1 : 0;
        pending += session.get(part,id).pending ? 1 : 0;
    }
    String readInfo;
    if (session.readPending()) readInfo="Reading the current patch from Summit...";
    else if (session.readStatus()==PatchRead::timedOut)
        readInfo="No valid reply. Match the USB ports and patch mode, then click Retry read or send the current patch from Backup.";
    else if (session.readStatus()==PatchRead::failed)
        readInfo="Could not request the patch. Check both Summit ports in Settings, then click Retry read.";
    const auto context = program + "    /    " + routeName + "    /    " + String(changes) + " changed"
        + (pending ? "    /    " + String(pending) + " pending" : "");
    auto bottom = getLocalBounds().reduced(24,0).removeFromBottom(52);
    if (panelOnly) {
        bottom=bottom.withLeft(patchTitle.getRight()+12).withRight(statusBox.getX()-10);
        String selectedValue=selectionVisible() ? str(p.label)+"   "+valueText(p,state.value()) : zoom.getText();
        if (state.pending && selectionVisible()) selectedValue+=str(" → ")+valueText(p,state.pending);
        label(g,bottom,noticeUntil>nowMs()?notice:readInfo.isNotEmpty()?readInfo:context+"    /    "+selectedValue,15,soft,true);
        return;
    }
    if (noticeUntil > nowMs()) label(g,bottom,notice,15,orange,true);
    else if (readInfo.isNotEmpty() && (page==0 || page==3 || page==4))
        label(g,bottom,readInfo,15,session.readPending()?blue:orange,true);
    else if (showingShapes()) {
        label(g,bottom,"Drag the graph for local cutoff. Shift-drag for resonance. Curves illustrate relative timings and response.",15,soft);
    }
    else if (page==0 && !selectionVisible()) {
        label(g,bottom,"Double-click the panel background to return to the full Summit.",14,soft);
    }
    else if (page == 0) {
        label(g,bottom.removeFromLeft(126),p.address(),14,p.localOnly()?purple:mint,true);
        label(g,bottom.removeFromRight(233), session.canEdit(part,selected) ?
            (state.pending ? (state.dispatched ? "Sent  /  unconfirmed" : "Queued") : str("Shift for fine  ·  Double-click to type"))
            : "Parameter output locked",14,state.pending ? orange : soft,false,Justification::centredRight);
        label(g,bottom,str(p.help),14,soft);
    } else label(g,bottom,patchText()+"    /    "+context,15,soft);
    if (page == 0) {
        auto infoArea=toolbar.withTrimmedLeft(364).withRight((target.isVisible()?target.getX():baseline.getX())-8);
        const auto compactContext=program+"  /  "+routeName;
        label(g,infoArea,infoArea.getWidth()<340 ? compactContext:context,15,textColour,true);
        if (showingShapes()) return;
        if (!detailed()) {
            auto info=getLocalBounds().reduced(24,0).removeFromBottom(138).removeFromTop(86);
            g.setColour(edge);
            g.fillRect(info.removeFromTop(1));
            if (instrument.showingMenu()) {
                auto lines=instrument.lines();
                auto screen=info.removeFromLeft(318).reduced(0,3);
                g.setColour(Colour(0xff12252e));
                g.fillRoundedRectangle(screen.toFloat(),5);
                g.setColour(Colour(0xffc5efff));
                g.setFont(Font(FontOptions(Font::getDefaultMonospacedFontName(),17,Font::plain)));
                auto rows=screen.reduced(14,3);
                for (const auto& line:lines)
                    g.drawFittedText(line,rows.removeFromTop(18),Justification::centredLeft,1);
                info.removeFromLeft(20);
                label(g,info.removeFromTop(40),"Panel display    /    "+patchText(),16,mint,true);
                label(g,info.withTrimmedRight(simulated?118:0),str("Page −/+ to browse    ·    Esc to close    ·    Mod Map for routes"),14,soft);
                return;
            }
            auto top=info.removeFromTop(40);
            if (!selectionVisible()) {
                label(g,top,zoom.getText(),18,textColour,true);
                label(g,info.withTrimmedRight(simulated?234:0).withTrimmedBottom(6),
                    zoom.getSelectedId()==8 ? "Drag the wheels. Pitch springs back. Use Hold to latch Animate pads."
                        : "Select a control for details.",14,soft);
                return;
            }
            label(g,top.removeFromLeft(244).withTrimmedRight(16),str(p.name),17,textColour,true);
            auto number=[&](const String& title, const String& value, Colour color, int width) {
                label(g,top.removeFromLeft(width),title+"   "+value,15,color,true);
            };
            number(state.fromPatch()?"Patch":p.localOnly()?"Local":"Live",valueText(p,state.value()),state.fromPatch()?blue:p.localOnly()?purple:textColour,108);
            number("Ref",valueText(p,state.reference),purple,92);
            auto delta=state.value() && state.reference ? String(*state.value()-*state.reference) : str("—");
            number(str("Δ"),delta,state.modified()?orange:soft,78);
            number("Stored",valueText(p,state.stored),soft,105);
            number("Init",valueText(p,state.init),soft,78);
            number("Physical",valueText(p,state.physical),blue,128);
            if (state.pending) number("Edit",valueText(p,state.pending),orange,90);
            label(g,info.withTrimmedRight(simulated?234:0).withTrimmedBottom(6),
                simulated ? "Cyan = MIDI   /   Purple = local only   /   Orange = pending   /   Menus shows all 314 fields." :
                p.id=="local_master" ? "Master Volume is hardware only. The patch has no Master Volume value. Dragging here sets a local marker." :
                session.hasCurrent() ? "Blue = current Summit patch   /   Cyan = MIDI   /   Purple = local only   /   Orange = pending" :
                session.activeMulti() ? "Blue = Multi backup   /   Select A or B to see the values for that part." :
                session.activeSingle() ? "Blue = Single backup   /   Cyan = MIDI   /   Purple = local only   /   Orange = pending" :
                session.readPending() ? "Waiting for patch values. You can leave parameter output locked." :
                !devices.inputOpen() || !devices.outputOpen() ? "Select the Summit MIDI input and output in Settings, or import a patch backup." :
                "Click Read patch or enable Auto-read in Settings. You can also send the current patch from Summit Backup.",14,soft);
            return;
        }
        label(g,previous.getBounds().withX(previous.getRight()).withWidth(86),
              String(largePage+1)+" / "+String(pageCount),15,textColour,true,Justification::centred);
        label(g,next.getBounds().translated(55,0).withWidth(getWidth()-500),
              str(p.name)+"    /    "+(p.localOnly()?"Local only":"MIDI")+"    /    "+str(p.range),
              14,p.localOnly()?purple:mint,true);
    }
    if (page == 2) {
        panel(g,body,"SYSEX CAPTURE     /     ONE CHANGE AT A TIME",mint);
        auto r = body.reduced(20,0).withTrimmedTop(40);
        label(g,r.removeFromTop(24),simulated ? "Use Test frame twice to try a comparison. Generated frames stay inside the simulator."
            : str("On Summit, open Settings → Backup. Select PCurrent or Mcurrent, choose USBport and press Go."),16);
        label(g,r.removeFromTop(24),"Pin the first complete frame with Set A. Change one value, repeat the transfer and choose Set B.",15,soft);
        auto& c = session.capture;
        label(g,r.removeFromTop(30),"Latest    " + String(c.latest().size()) + " bytes     /     A    " + String(c.a().size())
            + "     /     B    " + String(c.b().size()) + "           " + preview(c.latest(),14),15,purple,true);
        label(g,notes.getBounds().translated(0,43),"Byte differences    /    Candidate offsets only. Export includes the original frames.",14,soft);
    }
    if (page == 3) {
        auto left = body.withWidth(body.getWidth()/2-7);
        auto right = body.withTrimmedLeft(left.getWidth()+14);
        panel(g,left,"MIDI CONNECTION",mint);
        panel(g,right,"CHANNEL ROUTING",blue);
        auto fieldTitle = [&](Component& c, String s) { label(g,c.getBounds().translated(0,-29),s,14,soft,true); };
        fieldTitle(endpoint,"Source");
        fieldTitle(inputs,"MIDI input");
        fieldTitle(outputs,"MIDI output");
        fieldTitle(mode,"Patch mode on the instrument");
        fieldTitle(global,"Global channel");
        fieldTitle(chA,"Part A");
        fieldTitle(chB,"Part B");
        auto info = left.reduced(24,0).withTrimmedTop(338);
        label(g,info.removeFromTop(28),simulated ? "Offline  /  No MIDI ports are open" :
            String("Input   ") + (devices.inputOpen()?"open":"closed") + "     /     Output   " + (devices.outputOpen()?"open":"closed"),16,mint,true);
        for (auto line : {"Use USB MIDI and match both Summit ports.",
                          "Set Local On and CC/NRPN to Rec+Tran.",
                          "Export pinned frames before changing settings."})
            label(g,info.removeFromTop(24),line,14,soft);
        info = right.reduced(24,0).withTrimmedTop(392);
        label(g,info.removeFromTop(24),route.valid() ? "FM output requires firmware confirmation." : "Use three distinct MIDI channels.",14,orange,true);
        label(g,info.removeFromTop(24),"USB keys play even with parameter output off.",14,soft);
        label(g,info.removeFromTop(24),"For patch changes set Bank/Patch to Rec+Tran.",14,soft);
    }
}

bool Studio::smoke(const File& directory) {
    stopTimer();
    if (!menus.checkInventory() || !NoteMonitor::checkPitch()) return false;
    setVisible(true); // JUCE hit testing skips invisible roots, even offscreen.
    if (!directory.createDirectory()) return false;
    TemporaryFile scratch;
    if (!PatchNames::test(scratch.getFile())) {
        Logger::writeToLog("Patch name lookup check failed");
        return false;
    }
    scratch.getFile().deleteRecursively();
    if (patchTitle.getText().isEmpty() || patchTitle.getText()!=str(session.patchName)
        || !programs.getText().contains(patchTitle.getText()) || names.loading()) return false;
    patchTitle.setText("Studio test",sendNotificationSync);
    if (session.patchName!="Studio test") return false;
    move.onClick();
    if (!session.get(part,selected).modified()) return false;
    for (auto& c : controls) {
        c->select();
        const auto& p=registry[c->id];
        const auto& state=session.get(part,c->id);
        if (!state.value()) return false;
        const int value=state.value()==p.low ? p.high : p.low;
        c->change(value);
        if (p.localOnly() ? state.local!=value || state.pending.has_value() : state.pending!=value) return false;
    }
    patch.onClick();
    if (session.patchName=="Studio test" || patchTitle.getText()!=str(session.patchName)) return false;
    if (destination()!=PatchSlot{1,1}) return false;
    bank.setSelectedId(3,sendNotificationSync);
    programs.setSelectedId(18,sendNotificationSync);
    if (session.displayedSlot()!=PatchSlot{1,1}) return false;
    loadPatch.onClick();
    if (session.displayedSlot()!=PatchSlot{3,17} || patchTitle.getText()!=str(session.patchName)) return false;
    backPatch.onClick();
    if (session.displayedSlot()!=PatchSlot{3,16}) return false;
    for (const auto& item:hardware::panelItems) if (item.shape==hardware::Shape::key) {
        auto box=instrument.itemBounds(item).toFloat();
        auto keyEvent=[&](float index,float height) {
            auto point=box.getRelativePoint(index/36.f,height);
            auto local=instrument.getLocalPoint(this,point);
            return MouseEvent{Desktop::getInstance().getMainMouseSource(),local,
                ModifierKeys::leftButtonModifier,1,0,0,0,0,&instrument,&instrument,{},local,{},1,false};
        };
        instrument.mouseDown(keyEvent(.5f,.9f));
        if (!session.keys()[36]) return false;
        instrument.mouseDrag(keyEvent(.84f,.35f));
        if (session.keys()[36] || !session.keys()[37]) return false;
        instrument.mouseDrag(keyEvent(35.5f,.9f));
        if (session.keys()[37] || !session.keys()[96]) return false;
        instrument.mouseUp(keyEvent(35.5f,.9f));
        if (session.keys()!=Session::Keys{}) return false;
    }
    for (auto& item:hardware::panelItems) if (item.access=="program_change") {
        const auto point=instrument.itemBounds(item).getCentre();
        if (getComponentAt(point)!=&instrument) return false;
        const auto local=instrument.getLocalPoint(this,point).toFloat();
        instrument.mouseDown(MouseEvent{Desktop::getInstance().getMainMouseSource(),local,
            ModifierKeys::leftButtonModifier,1,0,0,0,0,&instrument,&instrument,{},local,{},1,false});
        if (session.displayedSlot()!=PatchSlot{3,item.name=="Patch -" ? 15 : 16}) return false;
    }
    patch.onClick();
    if (session.displayedSlot()!=PatchSlot{3,17}) return false;
    for (auto& item:hardware::panelItems) if (item.context=="Menu selection" || item.name=="Save") {
        const auto point=instrument.itemBounds(item).getCentre();
        if (getComponentAt(point)!=&instrument) return false;
        const auto local=instrument.getLocalPoint(this,point).toFloat();
        instrument.mouseDown(MouseEvent{Desktop::getInstance().getMainMouseSource(),local,
            ModifierKeys::leftButtonModifier,1,0,0,0,0,&instrument,&instrument,{},local,{},1,false});
        if (page!=0 || !instrument.showingMenu() || menus.isVisible() || instrument.lines()[0].isEmpty()) return false;
        if (item.name=="Osc" && !instrument.lines()[1].contains("Diverge")) return false;
        if (item.name=="Mod" && !instrument.lines()[0].contains("Slot 1")) return false;
        instrument.closeDisplay();
    }
    auto hit=[&](std::string_view section,std::string_view name) {
        for (const auto& item:hardware::panelItems) if (item.section==section && item.name==name) {
            auto point=instrument.itemBounds(item).getCentre();
            if (getComponentAt(point)!=&instrument) return false;
            auto local=instrument.getLocalPoint(this,point).toFloat();
            MouseEvent event{Desktop::getInstance().getMainMouseSource(),local,
                ModifierKeys::leftButtonModifier,1,0,0,0,0,&instrument,&instrument,{},local,{},1,false};
            instrument.mouseDown(event);
            instrument.mouseUp(event);
            return instrument.showingMenu();
        }
        return false;
    };
    for (const auto& item:hardware::panelItems) if (item.shape==hardware::Shape::wheel) {
        auto bounds=instrument.itemBounds(item);
        auto local=instrument.getLocalPoint(this,bounds.getCentre().withY(bounds.getY()+2)).toFloat();
        MouseEvent event{Desktop::getInstance().getMainMouseSource(),local,
            ModifierKeys::leftButtonModifier,1,0,0,0,0,&instrument,&instrument,{},local,{},1,false};
        instrument.mouseDown(event);
        const bool pitch=item.name=="Pitch";
        const auto before=session.indicators(part).wheels;
        if (pitch ? before.pitch!=16383 : before.modulation!=127) return false;
        instrument.mouseUp(event);
        const auto after=session.indicators(part).wheels;
        if (pitch ? after.pitch!=8192 : after.modulation!=127) return false;
        instrument.mouseDoubleClick(event);
        if (session.indicators(part).wheels!=PerformanceState{}) return false;
    }
    if (!hit("Animate","Hold") || !hit("Animate","Animate 2") || session.indicators(part).animate[1]!=1 ||
        !hit("Animate","Hold") || session.indicators(part).animate[1]!=0) return false;
    if (!hit("Menu","Mod") || !hit("Menu","Page Next") || !instrument.lines()[0].contains("Slot 2")) return false;
    if (!hit("Menu","Page Previous") || !instrument.lines()[0].contains("Slot 1")) return false;
    show(6);
    if (!shapes.isVisible() || !instrument.isVisible()) return false;
    const auto cutoffId=findParameter("local_filter_frequency");
    const auto initial=session.displayValue(part,"local_filter_frequency");
    const auto pos=shapes.getLocalBounds().toFloat().getRelativePoint(.3f,.5f);
    MouseEvent sweep{Desktop::getInstance().getMainMouseSource(),pos,ModifierKeys::leftButtonModifier,
        1,0,0,0,0,&shapes,&shapes,{},pos,{},1,false};
    shapes.mouseDown(sweep);
    shapes.mouseUp(sweep);
    if (!initial || session.get(part,cutoffId).value()==initial || !session.get(part,cutoffId).local) return false;
    instrument.onEdit(cutoffId,*initial);
    show(0);
    if (shapes.isVisible()) return false;
    if (!hit("Menu","Osc") || !hit("Menu","Page Next") || !instrument.lines()[1].contains("KeySync")
        || !hit("Menu","Row 3") || !instrument.lines()[2].endsWith(">")) return false;
    const auto before=session.indicators(part);
    if (!hit("Voice","Voice Mode") || !instrument.lines()[1].contains("Voice Mode")) return false;
    if (!hit("LFO 1","Type") || !instrument.lines()[1].contains("Type")) return false;
    const auto after=session.indicators(part);
    if (before.voice==after.voice || before.lfoType[0]==after.lfoType[0]) return false;
    if (!hit("Animate","Animate 1") || !instrument.lines()[1].contains("1 route")) return false;
    if (session.indicators(part).animate[0]!=0) return false;
    if (!hit("Mod Envelopes","Select") || !instrument.lines()[0].contains("MOD ENVELOPE")) return false;
    if (!hit("Mod Envelopes","Select") || !keyPressed(KeyPress(KeyPress::escapeKey))) return false;
    show(5);
    modMap.inspect(16);
    if (page!=0 || !instrument.lines()[0].contains("FxSlot 1") || !instrument.lines()[1].contains("Animate2")) return false;
    instrument.closeDisplay();
    menus.open("Osc");
    controls.front()->select();
    sample.onClick();
    setA.onClick();
    sample.onClick();
    setB.onClick();
    if (session.capture.a().empty() || session.capture.b().empty()) return false;
    move.onClick();
    noticeUntil = 0;
    for (int width : {980,1560,1160}) {
        setSize(width,width==980 ? 660 : width==1560 ? 794 : 750);
        if (width==1560) {
            show(0);
            if (!hit("Menu","Osc")) return false;
            FileOutputStream out(directory.getChildFile("osc-display.png"));
            if (!out.openedOk() || !out.setPosition(0) || out.truncate().failed() ||
                !PNGImageFormat().writeImageToStream(createComponentSnapshot(getLocalBounds()),out)) return false;
            instrument.closeDisplay();
        }
        for (int i=0;i<int(tabs.size());++i) {
            show(i);
            auto image = createComponentSnapshot(getLocalBounds());
            FileOutputStream out(directory.getChildFile(String(width)+"-"+String(i)+".png"));
            if (!out.openedOk() || !out.setPosition(0) || out.truncate().failed() || !PNGImageFormat().writeImageToStream(image,out)) return false;
        }
    }
    show(0);
    constexpr int expectedCounts[] {0,56,1,7,18,13,4,13,0};
    for (int z : {1,2,3,4,5,6,7,8,99}) {
        zoom.setSelectedId(z,sendNotificationSync);
        const int count=int(std::count_if(controls.begin(),controls.end(),[](auto& c){return c->isVisible();}));
        if (count != (z==99 ? 12 : expectedCounts[z])) return false;
        if ((count>0) != selectionVisible() || (!count && restore.isEnabled())) return false;
        auto image=createComponentSnapshot(getLocalBounds());
        if (!image.isValid()) return false;
        FileOutputStream out(directory.getChildFile("panel-"+String(z)+".png"));
        if (!out.openedOk() || !out.setPosition(0) || out.truncate().failed() || !PNGImageFormat().writeImageToStream(image,out)) return false;
        for (auto& c : controls) {
            if (z==1 && !c->isVisible()) return false;
            if (c->isVisible() && !getLocalBounds().contains(c->getBounds())) return false;
            if (c->isVisible() && getComponentAt(c->getBounds().getCentre()) != c.get()) {
                Logger::writeToLog("Missed control " + str(registry[c->id].name) + " in view " + String(z));
                return false;
            }
        }
    }
    std::array<bool,registry.size()> seen{};
    for (int i=0;i<pageCount;++i) {
        for (auto& c:controls) if (c->isVisible()) {
            if (seen[c->id] || getComponentAt(c->getBounds().getCentre())!=c.get()) return false;
            seen[c->id]=true;
        }
        next.onClick();
    }
    for (int id:controlIds) if (!seen[id]) return false;
    zoom.setSelectedId(1,sendNotificationSync);
    isolate.onClick();
    if (zoom.isVisible() || tabs[0].isVisible() || !instrument.isVisible()) return false;
    setSize(2100,706);
    {
        auto image=createComponentSnapshot(getLocalBounds());
        FileOutputStream out(directory.getChildFile("summit.png"));
        if (!out.openedOk() || !out.setPosition(0) || out.truncate().failed() || !PNGImageFormat().writeImageToStream(image,out)) return false;
    }
    if (!keyPressed(KeyPress(KeyPress::escapeKey)) || !zoom.isVisible() || !tabs[0].isVisible()) return false;
    if (!hit("Master","Multi") || !session.routing.multi) return false;
    if (!hit("Multimode","Split") || session.indicators(part).multiMode!=1) return false;
    if (!hit("Master","Single") || session.routing.multi) return false;
    mode.setSelectedId(2,sendNotificationSync);
    target.setSelectedId(2,sendNotificationSync);
    if (part != Part::b || !session.routing.multi) return false;
    disconnect.onClick();
    if (session.connected || session.armed) return false;
    disconnect.onClick();
    if (!session.connected || !session.armed) return false;
    mode.setSelectedId(1,sendNotificationSync);
    simulated=false;
    endpoint.setSelectedId(2,dontSendNotification);
    // No cache, network request, incoming MIDI or manual refresh on first opening USB.
    for (bool multi : {true,false}) {
        session.configure({multi,1,2,3},false,false,false,0);
        sync();
        for (int b=1;b<=4;++b) {
            bank.setSelectedId(b,sendNotificationSync);
            if (programs.getNumItems()!=128 || names.loading()) return false;
            for (int n=0;n<128;++n) {
                const auto name=names.lookup(multi,{b,n});
                if (name.trim().isEmpty() || !programs.getItemText(n).endsWith(name)) return false;
            }
        }
    }
    session.configure({},false,true,true,0);
    sync();
    if (!patch.isVisible() || !readPatch.isVisible() || patchText()!="Choose a patch") return false;
    session.receive(CC{0xb0,32,1},0);
    session.receive(ProgramChange{0xc0,8},0);
    sync();
    if (patchTitle.getText()!="Little Grey Bass" || !programs.getText().contains("Little Grey Bass")) return false;
    session.receive(CC{0xb0,32,3},1);
    session.receive(ProgramChange{0xc0,17},2);
    sync();
    if (patchTitle.getText()!="Spacejazz Ranger" || destination()!=PatchSlot{3,17}) return false;
    patchTitle.setText("Custom patch",sendNotificationSync);
    session.receive(ProgramChange{0xc0,18},3);
    sync();
    if (patchText()!="Program 018" || !currentName().isEmpty()) return false;
    session.receive(CC{0xb0,32,3},4);
    session.receive(ProgramChange{0xc0,17},5);
    sync();
    if (patchTitle.getText()!="Custom patch" || devices.inputOpen() || devices.outputOpen()) return false;
    setSize(980,660);
    session.enablePatches(true);
    sync();
    noticeUntil=0;
    for (auto* button:{&patch,&backPatch,&loadPatch,&readPatch,&lockPatches,&importFile})
        if (getComponentAt(button->getBounds().getCentre())!=button) return false;
    auto checkImage=[&](String file) {
        auto image=createComponentSnapshot(getLocalBounds());
        FileOutputStream out(directory.getChildFile(file+".png"));
        return out.openedOk() && out.setPosition(0) && out.truncate().wasOk() && PNGImageFormat().writeImageToStream(image,out);
    };
    if (!checkImage("usb-simulated")) return false;
    show(3);
    if (!autoRead.isVisible() || !fetchNames.isVisible() || !body.contains(fetchNames.getBounds())
        || !checkImage("usb-settings")) return false;
    show(0);
    // Hardware-style session with a fake read callback. No real endpoints are open.
    session.enableAutoRead(true,10);
    int reads=0;
    auto tick=[&](TimeMs now) {
        session.tick(now,{},{},[&](BufferMode buffer){ ++reads; return (buffer==BufferMode::multi)==session.routing.multi; });
        sync();
    };
    tick(220);
    if (reads!=1 || readPatch.getButtonText()!="Reading...") return false;
    tick(2300);
    if (readPatch.getButtonText()!="Retry read" || !checkImage("usb-timeout")) return false;
    const auto multiPath=SystemStats::getEnvironmentVariable("SUMMIT_TEST_MULTI",{});
    if (multiPath.isNotEmpty()) {
        MemoryBlock file;
        if (!File(multiPath).loadFileAsData(file) || file.getSize()!=MultiPatch::size) return false;
        auto bytes=std::span<const Byte>(static_cast<const Byte*>(file.getData()),file.getSize());
        session.configure({true,1,2,3},false,true,true,2400);
        session.enableAutoRead(true,2400);
        session.receive(ProgramChange{0xc0,0},2410);
        tick(2600);
        session.receive(bytes,2610);
        if (reads!=2 || !session.hasCurrent() || !session.activeMulti()) return false;
        setSize(1560,794);
        for (const auto side:{Part::a,Part::b}) {
            target.setSelectedId(side==Part::a ? 1 : 2,sendNotificationSync);
            sync();
            if (part!=side || patchTitle.getText()!=str(session.activeMulti()->name)) return false;
            for (const auto& control:controls) {
                if (registry[control->id].id=="local_master") continue;
                auto v=session.get(side,control->id).value();
                if (!v || !control->getTooltip().contains(valueText(registry[control->id],v))) return false;
            }
            if (!checkImage(side==Part::a ? "private-part-a" : "private-part-b")) return false;
        }
        if (!session.importMulti(bytes)) return false;
        sync();
        if (!session.previewing() || linkFile.isVisible() || !importFile.isVisible()) return false;
    }
    session.configure({},false,true,true,2400);
    part=Part::single;
    reads=0;
    sync();
    const auto path=SystemStats::getEnvironmentVariable("SUMMIT_TEST_SINGLE",{});
    if (path.isEmpty()) return true;
    MemoryBlock data;
    if (!File(path).loadFileAsData(data) || data.getSize()!=SinglePatch::size) return false;
    auto bytes=std::span<const Byte>(static_cast<const Byte*>(data.getData()),data.getSize());
    const auto decoded=SinglePatch::parse(bytes);
    if (!decoded || session.importSingles(bytes)!=1) return false;
    sync();
    if (!decoded->slot) {
        if (!linkFile.isVisible() || patchTitle.getText()!=str(decoded->name)) return false;
        bank.setSelectedId(1,sendNotificationSync);
        programs.setSelectedId(1,sendNotificationSync);
        linkFile.onClick();
    }
    const auto address=decoded->slot.value_or(PatchSlot{1,0});
    session.receive(CC{0xb0,32,Byte(address.bank)},6);
    session.receive(ProgramChange{0xc0,Byte(address.number)},7);
    sync();
    if (!session.activeSingle() || patchTitle.getText()!=str(decoded->name)) return false;
    // Repeat without the imported file or linked slot. Deliver it as the reply to a program change.
    if (!decoded->slot) {
        session.configure({},false,true,true,2500);
        session.enableAutoRead(true,2500);
        session.receive(CC{0xb0,32,1},2510);
        session.receive(ProgramChange{0xc0,8},2511);
        tick(2720);
        if (reads!=1 || session.activeSingle() || !session.readPending()) return false;
        session.receive(bytes,2730);
        sync();
        if (!session.hasCurrent() || session.readPending() || patchTitle.getText()!=str(decoded->name)
            || !programs.getText().contains(str(decoded->name)) || devices.inputOpen() || devices.outputOpen()) return false;
        for (const auto& control:controls) {
            if (registry[control->id].id=="local_master") continue;
            const auto& state=session.get(part,control->id);
            if (!state.fromPatch() || !control->getTooltip().contains(valueText(registry[control->id],state.value()))) return false;
        }
    }
    // Keep fixture images in the ignored local test directory.
    setSize(1560,794);
    noticeUntil=0;
    if (!checkImage("private-panel")) return false;
    show(6);
    if (!showingShapes() || !checkImage("private-shapes")) return false;
    show(0);
    instrument.openMenu("Osc");
    sync();
    if (!checkImage("private-oled")) return false;
    show(5);
    if (!checkImage("private-map")) return false;
    show(4);
    menus.open("Osc");
    if (!checkImage("private-osc")) return false;
    menus.open("Mod");
    return checkImage("private-mod");
}
} // namespace

std::unique_ptr<juce::Component> createStudio() { return std::make_unique<Studio>(); }
bool renderSmokeTest(const juce::File& path) { return std::make_unique<Studio>(true)->smoke(path); }
} // namespace summit
