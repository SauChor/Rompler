#include "PluginEditor.h"
#include "AirwinHost.h"
#include "dsp/Params.h"
#include <juce_audio_formats/juce_audio_formats.h>

using namespace rompler;

namespace {

class RomplerLookAndFeel : public juce::LookAndFeel_V4 {
public:
  RomplerLookAndFeel() {
    setColourScheme({
      juce::Colour(0xff1a1a1e), juce::Colour(0xff2a2a30), juce::Colour(0xffe8e8ec),
      juce::Colour(0xff4a4a52), juce::Colour(0xffe8e8ec), juce::Colour(0xff2a2a30),
      juce::Colour(0xffffffff), juce::Colour(0xff000000), juce::Colour(0xffffffff)
    });
  }
};

// ============================================================
// SampleView — waveform + draggable markers + drag-and-drop
// ============================================================
class SampleView : public juce::Component, public juce::FileDragAndDropTarget {
public:
  explicit SampleView(RomplerAudioProcessor& p) : proc_(p) {
    setWantsKeyboardFocus(false);
  }

  void paint(juce::Graphics& g) override {
    auto b = getLocalBounds().toFloat();
    g.setColour(juce::Colour(0xff121216));
    g.fillRoundedRectangle(b, 6.0f);

    auto smp = proc_.getInitSample();
    if (!smp || smp->length() < 2) {
      g.setColour(juce::Colours::grey);
      g.drawFittedText("Drop a sample here\nor click Load",
                       getLocalBounds(), juce::Justification::centred, 2);
      return;
    }

    int len = smp->length();
    const auto& data = smp->ch[0];
    float mid = b.getCentreY();
    float halfH = b.getHeight() * 0.45f;

    g.setColour(juce::Colour(0xff5ac8fa));
    int w = (int)b.getWidth();
    for (int x = 0; x < w; ++x) {
      int i0 = (int)((float)x / (float)w * len);
      int i1 = (int)((float)(x + 1) / (float)w * len);
      float mn = 0.0f, mx = 0.0f;
      for (int i = i0; i < i1 && i < len; ++i) {
        mn = std::min(mn, data[i]);
        mx = std::max(mx, data[i]);
      }
      g.drawVerticalLine((int)(b.getX() + x), mid - mx * halfH, mid - mn * halfH);
    }

    drawMarker(g, b, P_SMP_START, juce::Colours::white);
    drawMarker(g, b, P_SMP_END, juce::Colours::white);
    drawMarker(g, b, P_SMP_LOOP_START, juce::Colour(0xffffcc00));
    drawMarker(g, b, P_SMP_LOOP_END, juce::Colour(0xffffcc00));
  }

  void mouseDown(const juce::MouseEvent& e) override {
    if (!proc_.getInitSample()) return;
    float x = (float)e.x / (float)getWidth();
    struct M { float pos; };
    M ms[] = {
      {proc_.getSamplerParam(P_SMP_START)},
      {proc_.getSamplerParam(P_SMP_END)},
      {proc_.getSamplerParam(P_SMP_LOOP_START)},
      {proc_.getSamplerParam(P_SMP_LOOP_END)}
    };
    int best = -1; float bestDist = 1e9f;
    for (int i = 0; i < 4; ++i) {
      float d = std::fabs(ms[i].pos - x);
      if (d < bestDist) { bestDist = d; best = i; }
    }
    if (bestDist < 0.08f) dragMarker_ = best;
  }

  void mouseDrag(const juce::MouseEvent& e) override {
    if (dragMarker_ < 0) return;
    float x = juce::jlimit(0.0f, 1.0f, (float)e.x / (float)getWidth());
    static const ParamId ids[] = {P_SMP_START, P_SMP_END, P_SMP_LOOP_START, P_SMP_LOOP_END};
    proc_.setSamplerParam(ids[dragMarker_], x);
    repaint();
  }

  void mouseUp(const juce::MouseEvent&) override { dragMarker_ = -1; }

  bool isInterestedInFileDrag(const juce::StringArray&) override { return true; }
  void filesDropped(const juce::StringArray& files, int, int) override {
    if (!files.isEmpty()) proc_.loadUserSample(juce::File(files[0]));
  }

private:
  void drawMarker(juce::Graphics& g, juce::Rectangle<float> b, ParamId id, juce::Colour c) {
    float p = proc_.getSamplerParam(id);
    float x = b.getX() + p * b.getWidth();
    g.setColour(c);
    g.drawVerticalLine((int)x, b.getY(), b.getBottom());
  }

  RomplerAudioProcessor& proc_;
  int dragMarker_ = -1;
};

// ============================================================
// SoundTab — grouped sliders + choice combos
// ============================================================
class SoundTab : public juce::Component {
public:
  explicit SoundTab(RomplerAudioProcessor& p) : proc_(p) {
    addGroup("AMP", {P_AMP_ATTACK, P_AMP_DECAY, P_AMP_SUSTAIN, P_AMP_RELEASE});
    addGroup("FILTER", {P_FILTER_CUTOFF, P_FILTER_RES, P_FILTER_DRIVE, P_FILTER_ENV,
                        P_FILTER_KEYTRACK, P_FILTER_VEL});
    addGroup("FILTER ENV", {P_FILTER_ATTACK, P_FILTER_DECAY, P_FILTER_SUSTAIN, P_FILTER_RELEASE});
    addGroup("LFO", {P_LFO_RATE, P_LFO_PITCH, P_LFO_FILTER, P_LFO_AMP, P_LFO_PAN});
    addGroup("VOICE", {P_GLIDE, P_MASTER_GAIN});
    addChoice(P_FILTER_TYPE);
    addChoice(P_LFO_WAVE);
    addChoice(P_VOICE_MODE);
  }

  void resized() override {
    auto r = getLocalBounds().reduced(8);
    auto choices = r.removeFromBottom(30);
    r.removeFromBottom(6);

    int cols = 3;
    int gw = r.getWidth() / cols;
    int gh = r.getHeight() / 2;

    for (size_t i = 0; i < groups_.size(); ++i) {
      int col = (int)i % cols;
      int row = (int)i / cols;
      int x = r.getX() + col * gw;
      int y = r.getY() + row * gh;
      groups_[i]->comp.setBounds(x, y, gw - 4, gh - 4);
      layoutGroup(*groups_[i]);
    }

    if (!choices_.empty()) {
      int cw = choices.getWidth() / (int)choices_.size();
      for (size_t i = 0; i < choices_.size(); ++i) {
        choices_[i].first->setBounds(choices.getX() + (int)i * cw,
                                     choices.getY(), cw - 4, 26);
      }
    }
  }

private:
  struct Group {
    juce::GroupComponent comp;
    std::vector<std::unique_ptr<juce::Slider>> sliders;
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>> attachments;
    std::vector<std::unique_ptr<juce::Label>> labels;
  };

  void addGroup(const juce::String& name, std::initializer_list<ParamId> ids) {
    auto g = std::make_unique<Group>();
    g->comp.setText(name);
    addAndMakeVisible(g->comp);

    for (auto id : ids) {
      auto s = std::make_unique<juce::Slider>(
        juce::Slider::LinearHorizontal, juce::Slider::TextBoxRight);
      s->setTextBoxStyle(juce::Slider::TextBoxRight, false, 56, 16);
      auto* spec = &kSpecs[(int)id];
      g->attachments.push_back(
        std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
          proc_.apvts, spec->idString, *s));

      auto l = std::make_unique<juce::Label>();
      l->setText(spec->name, juce::dontSendNotification);
      l->setColour(juce::Label::textColourId, juce::Colours::lightgrey);
      l->setFont(juce::Font(11.0f));

      g->comp.addAndMakeVisible(*s);
      g->comp.addAndMakeVisible(*l);
      g->sliders.push_back(std::move(s));
      g->labels.push_back(std::move(l));
    }
    groups_.push_back(std::move(g));
  }

  void layoutGroup(Group& g) {
    auto inner = g.comp.getLocalBounds().reduced(6);
    inner.removeFromTop(14);
    if (g.sliders.empty()) return;
    int rowH = inner.getHeight() / (int)g.sliders.size();
    for (size_t i = 0; i < g.sliders.size(); ++i) {
      int y = inner.getY() + (int)i * rowH;
      g.labels[i]->setBounds(inner.getX(), y, inner.getWidth(), 14);
      g.sliders[i]->setBounds(inner.getX(), y + 14, inner.getWidth(), rowH - 16);
    }
  }

  void addChoice(ParamId id) {
    auto* spec = &kSpecs[(int)id];
    auto* cb = new juce::ComboBox();
    for (int i = 0; i < spec->numChoices; ++i) cb->addItem(spec->choices[i], i + 1);
    addAndMakeVisible(cb);
    choices_.push_back({ cb,
      std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(
        proc_.apvts, spec->idString, *cb) });
  }

  RomplerAudioProcessor& proc_;
  std::vector<std::unique_ptr<Group>> groups_;
  std::vector<std::pair<juce::ComboBox*,
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment>>> choices_;
};

// ===== continuation in Piece 8b =====

// ============================================================
// SamplerTab — waveform + controls
// ============================================================
class SamplerTab : public juce::Component {
public:
  explicit SamplerTab(RomplerAudioProcessor& p) : proc_(p), view_(p) {
    addAndMakeVisible(view_);
    addAndMakeVisible(loadBtn_);
    loadBtn_.onClick = [this] {
      chooser_ = std::make_unique<juce::FileChooser>(
        "Load sample", juce::File(), "*.wav;*.aif;*.aiff;*.flac;*.mp3");
      chooser_->launchAsync(juce::FileBrowserComponent::openMode,
        [this](const juce::FileChooser& fc) {
          auto f = fc.getResult();
          if (f.existsAsFile()) proc_.loadUserSample(f);
        });
    };
    addSlider(P_SMP_ROOT);
    addSlider(P_SMP_XFADE);
    addSlider(P_SMP_GAIN);
    addSlider(P_SMP_START);
    addSlider(P_SMP_END);
    addSlider(P_SMP_LOOP_START);
    addSlider(P_SMP_LOOP_END);
    addToggle(P_SMP_KEYTRACK);
    addToggle(P_SMP_REVERSE);
    addToggle(P_SMP_ONESHOT);
    addChoice(P_SMP_LOOP_MODE);
  }

  void resized() override {
    auto r = getLocalBounds().reduced(8);
    auto top = r.removeFromTop(30);
    loadBtn_.setBounds(top.removeFromLeft(100));
    r.removeFromTop(6);
    view_.setBounds(r.removeFromTop(220));
    r.removeFromTop(8);
    int colW = r.getWidth() / 4;
    int rowH = 80;
    int x = r.getX(), y = r.getY();
    int i = 0;
    for (auto& w : widgets_) {
      w->setBounds(x, y, colW - 6, rowH);
      x += colW;
      if (++i % 4 == 0) { x = r.getX(); y += rowH; }
    }
  }

private:
  void addSlider(ParamId id) {
    auto* s = new juce::Slider(juce::Slider::LinearHorizontal, juce::Slider::TextBoxRight);
    s->setTextBoxStyle(juce::Slider::TextBoxRight, false, 56, 16);
    addAndMakeVisible(s);
    attachments_.push_back(
      std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        proc_.apvts, kSpecs[(int)id].idString, *s));
    widgets_.push_back(s);
  }
  void addToggle(ParamId id) {
    auto* b = new juce::ToggleButton(kSpecs[(int)id].name);
    addAndMakeVisible(b);
    attachments_.push_back(
      std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(
        proc_.apvts, kSpecs[(int)id].idString, *b));
    widgets_.push_back(b);
  }
  void addChoice(ParamId id) {
    auto* cb = new juce::ComboBox();
    auto* spec = &kSpecs[(int)id];
    for (int i = 0; i < spec->numChoices; ++i) cb->addItem(spec->choices[i], i + 1);
    addAndMakeVisible(cb);
    attachments_.push_back(
      std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(
        proc_.apvts, spec->idString, *cb));
    widgets_.push_back(cb);
  }

  RomplerAudioProcessor& proc_;
  SampleView view_;
  juce::TextButton loadBtn_{ "Load" };
  std::unique_ptr<juce::FileChooser> chooser_;
  std::vector<juce::Component*> widgets_;
  std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::Attachment>> attachments_;
};

// ============================================================
// EffectSlotComponent — one Airwindows insert slot
// ============================================================
class EffectSlotComponent : public juce::Component {
public:
  EffectSlotComponent(RomplerAudioProcessor& p, int slot)
    : proc_(p), slot_(slot) {
    addAndMakeVisible(fxBtn_);
    addAndMakeVisible(prevBtn_);
    addAndMakeVisible(nextBtn_);
    addAndMakeVisible(search_);
    addAndMakeVisible(bypass_);
    addAndMakeVisible(in_);
    addAndMakeVisible(mix_);
    addAndMakeVisible(out_);

    fxBtn_.onClick = [this] { showMenu(); };
    prevBtn_.onClick = [this] { step(-1); };
    nextBtn_.onClick = [this] { step(1); };
    search_.setTextToShowWhenEmpty("Search", juce::Colours::grey);
    bypass_.setButtonText("Bypass");

    int base = slot_ == 0 ? P_AIR1_FX : P_AIR2_FX;
    in_.setTextBoxStyle(juce::Slider::TextBoxRight, false, 50, 16);
    mix_.setTextBoxStyle(juce::Slider::TextBoxRight, false, 50, 16);
    out_.setTextBoxStyle(juce::Slider::TextBoxRight, false, 50, 16);
    attachments_.push_back(
      std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        proc_.apvts, kSpecs[base + 2].idString, in_));
    attachments_.push_back(
      std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        proc_.apvts, kSpecs[base + 3].idString, mix_));
    attachments_.push_back(
      std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        proc_.apvts, kSpecs[base + 4].idString, out_));
    bypassAttach_ = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(
      proc_.apvts, kSpecs[base + 1].idString, bypass_);

    for (int i = 0; i < 10; ++i) {
      auto* s = new juce::Slider(
        juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::TextBoxBelow);
      s->setTextBoxStyle(juce::Slider::TextBoxBelow, false, 60, 16);
      addAndMakeVisible(s);
      attachments_.push_back(
        std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
          proc_.apvts, kSpecs[base + 5 + i].idString, *s));
      knobs_.push_back(s);

      auto* l = new juce::Label();
      l->setJustificationType(juce::Justification::centred);
      l->setColour(juce::Label::textColourId, juce::Colours::lightgrey);
      l->setFont(juce::Font(11.0f));
      addAndMakeVisible(l);
      labels_.push_back(l);
    }
    updateLabels();
  }

  void resized() override {
    auto r = getLocalBounds().reduced(6);
    auto top = r.removeFromTop(28);
    fxBtn_.setBounds(top.removeFromLeft(220));
    prevBtn_.setBounds(top.removeFromLeft(32));
    nextBtn_.setBounds(top.removeFromLeft(32));
    search_.setBounds(top.removeFromLeft(140));
    r.removeFromTop(6);
    auto row = r.removeFromTop(28);
    bypass_.setBounds(row.removeFromLeft(80));
    in_.setBounds(row.removeFromLeft(120));
    mix_.setBounds(row.removeFromLeft(120));
    out_.setBounds(row.removeFromLeft(120));
    r.removeFromTop(8);
    int cols = 5, rows = 2;
    int cw = r.getWidth() / cols;
    int ch = r.getHeight() / rows;
    for (int i = 0; i < 10; ++i) {
      int x = r.getX() + (i % cols) * cw;
      int y = r.getY() + (i / cols) * ch;
      knobs_[i]->setBounds(x, y, cw - 4, ch - 22);
      labels_[i]->setBounds(x, y + ch - 22, cw - 4, 18);
    }
  }

  void updateLabels() {
    int idx = proc_.getAirEffect(slot_);
    auto& fx = AirwinHost::effects();
    if (idx >= 0 && idx < (int)fx.size())
      fxBtn_.setButtonText(juce::String(fx[idx].name));
    else
      fxBtn_.setButtonText("FX");
    for (int i = 0; i < 10; ++i) {
      auto n = proc_.airHost.getParamName(slot_, i);
      labels_[i]->setText(n.isNotEmpty() ? n : "-", juce::dontSendNotification);
    }
  }

private:
  void showMenu() {
    juce::PopupMenu menu;
    juce::PopupMenu rec;
    for (const char* name : { "ToTape9", "Galactic3", "Pressure5", "Pop2", "ValhallaFreqEcho" }) {
      int idx = AirwinHost::findEffect(name);
      if (idx >= 0) rec.addItem(idx + 1, name);
    }
    menu.addSubMenu("Recommended", rec);
    menu.addSeparator();

    auto& fx = AirwinHost::effects();
    auto filter = search_.getText();
    for (int i = 0; i < (int)fx.size(); ++i) {
      if (filter.isNotEmpty() && !juce::String(fx[i].name).containsIgnoreCase(filter)) continue;
      menu.addItem(i + 1, fx[i].name);
    }

    menu.showMenuAsync(
      juce::PopupMenu::Options().withTargetComponent(fxBtn_),
      [this](int result) {
        if (result > 0) {
          proc_.setAirEffect(slot_, result - 1);
          updateLabels();
        }
      });
  }

  void step(int dir) {
    int cur = proc_.getAirEffect(slot_);
    int next = AirwinHost::neighborIndex(cur, dir);
    proc_.setAirEffect(slot_, next);
    updateLabels();
  }

  RomplerAudioProcessor& proc_;
  int slot_;
  juce::TextButton fxBtn_{ "FX" }, prevBtn_{ "<" }, nextBtn_{ ">" };
  juce::TextEditor search_;
  juce::ToggleButton bypass_;
  juce::Slider in_, mix_, out_;
  std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> bypassAttach_;
  std::vector<juce::Slider*> knobs_;
  std::vector<juce::Label*> labels_;
  std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::Attachment>> attachments_;
};

// ============================================================
// EffectsTab — two slots side by side
// ============================================================
class EffectsTab : public juce::Component {
public:
  explicit EffectsTab(RomplerAudioProcessor& p)
    : slot1_(p, 0), slot2_(p, 1) {
    addAndMakeVisible(slot1_);
    addAndMakeVisible(slot2_);
  }
  void resized() override {
    auto r = getLocalBounds().reduced(8);
    int half = r.getWidth() / 2;
    slot1_.setBounds(r.removeFromLeft(half - 4));
    r.removeFromLeft(8);
    slot2_.setBounds(r);
  }
private:
  EffectSlotComponent slot1_, slot2_;
};

// ============================================================
// MainComponent — the whole window
// ============================================================
class RomplerAudioProcessorEditor::MainComponent : public juce::Component, private juce::Timer {
public:
  explicit MainComponent(RomplerAudioProcessor& p) : proc_(p) {
    addAndMakeVisible(title_);
    title_.setText("ROMPLER", juce::dontSendNotification);
    title_.setFont(juce::Font(22.0f, juce::Font::bold));
    title_.setColour(juce::Label::textColourId, juce::Colours::white);

    addAndMakeVisible(program_);
    for (int i = 0; i < kNumPrograms; ++i) program_.addItem(kPrograms[i].name, i + 1);
    program_.setSelectedId(1, juce::dontSendNotification);
    program_.onChange = [this] {
      proc_.setCurrentProgram(program_.getSelectedItemIndex());
    };

    addAndMakeVisible(status_);
    status_.setColour(juce::Label::textColourId, juce::Colours::grey);

    addAndMakeVisible(meter_);

    tabs_.addTab("SOUND", juce::Colour(0xff2a2a30), new SoundTab(proc_), true);
    tabs_.addTab("SAMPLER", juce::Colour(0xff2a2a30), new SamplerTab(proc_), true);
    tabs_.addTab("EFFECTS", juce::Colour(0xff2a2a30), new EffectsTab(proc_), true);
    addAndMakeVisible(tabs_);

    addAndMakeVisible(keyboard_);
    keyboard_.setAvailableRange(21, 108);
    keyboard_.setKeyWidth(22.0f);

    startTimerHz(20);
  }

  void resized() override {
    auto r = getLocalBounds();
    auto header = r.removeFromTop(48);
    title_.setBounds(header.removeFromLeft(160).reduced(8, 0));
    program_.setBounds(header.removeFromLeft(220).reduced(6, 10));
    status_.setBounds(header.removeFromLeft(260).reduced(6, 10));
    meter_.setBounds(header.removeFromRight(180).reduced(8, 12));

    auto kb = r.removeFromBottom(110);
    keyboard_.setBounds(kb.reduced(8));

    tabs_.setBounds(r.reduced(6));
  }

  void paint(juce::Graphics& g) override {
    g.fillAll(juce::Colour(0xff1a1a1e));
  }

private:
  void timerCallback() override {
    meter_.setLevel(proc_.meterLevel.load());
    if (!proc_.isBankReady())
      status_.setText("Building factory sounds...", juce::dontSendNotification);
    else
      status_.setText("Ready", juce::dontSendNotification);
    int cur = proc_.getCurrentProgram();
    if (program_.getSelectedItemIndex() != cur)
      program_.setSelectedId(cur + 1, juce::dontSendNotification);
  }

  class Meter : public juce::Component {
  public:
    void setLevel(float v) { level_ = v; repaint(); }
    void paint(juce::Graphics& g) override {
      g.setColour(juce::Colour(0xff2a2a30));
      g.fillRoundedRectangle(getLocalBounds().toFloat(), 4.0f);
      float w = getWidth() * juce::jlimit(0.0f, 1.0f, level_);
      g.setColour(level_ > 0.9f ? juce::Colours::red : juce::Colour(0xff5ac8fa));
      g.fillRoundedRectangle(getLocalBounds().toFloat().withWidth(w), 4.0f);
    }
  private:
    float level_ = 0.0f;
  };

  RomplerAudioProcessor& proc_;
  juce::Label title_, status_;
  juce::ComboBox program_;
  Meter meter_;
  juce::TabbedComponent tabs_{ juce::TabbedButtonBar::TabsAtTop };
  juce::MidiKeyboardComponent keyboard_{ proc_.keyboardState,
                                        juce::MidiKeyboardComponent::horizontalKeyboard };
};

} // namespace

// ============================================================
// Editor implementation
// ============================================================
RomplerAudioProcessorEditor::RomplerAudioProcessorEditor(RomplerAudioProcessor& p)
  : AudioProcessorEditor(&p), processor_(p) {
  setLookAndFeel(new RomplerLookAndFeel());
  main_ = std::make_unique<MainComponent>(p);
  addAndMakeVisible(*main_);
  setResizable(true, true);
  setSize(1100, 760);
}

void RomplerAudioProcessorEditor::paint(juce::Graphics& g) {
  g.fillAll(juce::Colour(0xff1a1a1e));
}

void RomplerAudioProcessorEditor::resized() {
  main_->setBounds(getLocalBounds());
}
