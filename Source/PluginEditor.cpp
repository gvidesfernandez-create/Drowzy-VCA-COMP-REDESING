#include "PluginEditor.h"
#include <cmath>

namespace {
const juce::Colour panel { 0xff10131a }, panelRaised { 0xff1a1d24 }, panelDeep { 0xff080b12 },
                   gold { 0xffd5a76a }, goldLight { 0xfff3d39a }, brass { 0xffb98243 },
                   brassDark { 0xff55391f }, cream { 0xfff1e4cf }, blueFace { 0xff8db9f4 },
                   blueDeep { 0xff3769bb }, electric { 0xff5db4ff }, redPeak { 0xffa92e38 },
                   ledOff { 0xff30271f };
constexpr int kW = 1536, kH = 1024;

juce::Font serif(float size, int style = juce::Font::bold) {
    return juce::Font(juce::FontOptions("Georgia", size, style));
}

float dbOf(float linear) {
    return linear > 1.0e-6f ? 20.0f * std::log10(linear) : -120.0f;
}

void screw(juce::Graphics& g, float x, float y, float radius = 11.0f) {
    g.setColour(juce::Colours::black.withAlpha(0.65f));
    g.fillEllipse(x - radius - 2.0f, y - radius + 2.0f, (radius + 2.0f) * 2.0f, (radius + 2.0f) * 2.0f);
    g.setGradientFill(juce::ColourGradient(goldLight, x - radius, y - radius,
                                           brassDark, x + radius, y + radius, false));
    g.fillEllipse(x - radius, y - radius, radius * 2.0f, radius * 2.0f);
    g.setColour(panelDeep);
    g.fillEllipse(x - radius * 0.64f, y - radius * 0.64f, radius * 1.28f, radius * 1.28f);
    g.setColour(brass);
    g.drawLine(x - radius * 0.42f, y + radius * 0.28f, x + radius * 0.42f, y - radius * 0.28f, 2.2f);
}

void led(juce::Graphics& g, float x, float y, bool on, juce::Colour colour, float radius = 7.0f) {
    if (on) {
        g.setColour(colour.withAlpha(0.28f));
        g.fillEllipse(x - radius * 2.0f, y - radius * 2.0f, radius * 4.0f, radius * 4.0f);
    }
    g.setColour(on ? colour : ledOff);
    g.fillEllipse(x - radius, y - radius, radius * 2.0f, radius * 2.0f);
    g.setColour(juce::Colours::white.withAlpha(on ? 0.42f : 0.08f));
    g.drawLine(x - radius * 0.45f, y - radius * 0.45f, x + radius * 0.2f, y - radius * 0.45f, 1.0f);
}

void drawMetalPanel(juce::Graphics& g, juce::Rectangle<float> area, float corner = 5.0f) {
    g.setColour(juce::Colours::black.withAlpha(0.55f));
    g.fillRoundedRectangle(area.translated(1.5f, 2.0f), corner);
    g.setGradientFill(juce::ColourGradient(juce::Colour(0xff252932), area.getX(), area.getY(),
                                           juce::Colour(0xff080b11), area.getRight(), area.getBottom(), false));
    g.fillRoundedRectangle(area, corner);
    g.setColour(gold.withAlpha(0.62f));
    g.drawRoundedRectangle(area, corner, 1.3f);
    g.setColour(juce::Colours::white.withAlpha(0.035f));
    for (float y = area.getY() + 5.0f; y < area.getBottom() - 3.0f; y += 4.0f)
        g.drawHorizontalLine(juce::roundToInt(y), area.getX() + 3.0f, area.getRight() - 3.0f);
}
}

DrowzyLook::DrowzyLook() {
    setColour(juce::Slider::textBoxTextColourId, cream);
    setColour(juce::Slider::textBoxBackgroundColourId, panelDeep.withAlpha(0.88f));
    setColour(juce::Slider::textBoxOutlineColourId, brassDark.withAlpha(0.8f));
    setColour(juce::ComboBox::backgroundColourId, panelDeep);
    setColour(juce::ComboBox::textColourId, cream);
    setColour(juce::ComboBox::outlineColourId, brassDark);
    setColour(juce::ComboBox::arrowColourId, gold);
    setColour(juce::TextButton::buttonColourId, panelRaised);
    setColour(juce::TextButton::buttonOnColourId, brassDark);
    setColour(juce::TextButton::textColourOffId, goldLight);
    setColour(juce::TextButton::textColourOnId, cream);
    setColour(juce::PopupMenu::backgroundColourId, panelDeep);
    setColour(juce::PopupMenu::textColourId, cream);
}

void DrowzyLook::drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height, float pos,
                                  float start, float end, juce::Slider& s) {
    const float cx = x + width * 0.5f;
    const float cy = y + height * 0.5f;
    const float r = juce::jmax(9.0f, juce::jmin(width * 0.5f, height * 0.5f) - 17.0f);
    const float faceR = r * 0.79f;

    // Bezel, shadow and dark knurled ring.
    g.setColour(juce::Colours::black.withAlpha(0.58f));
    g.fillEllipse(cx - r + 2.0f, cy - r + 5.0f, r * 2.0f, r * 2.0f);
    g.setGradientFill(juce::ColourGradient(juce::Colour(0xff292b30), cx - r, cy - r,
                                           juce::Colour(0xff05070b), cx + r, cy + r, false));
    g.fillEllipse(cx - r, cy - r, r * 2.0f, r * 2.0f);
    g.setColour(brass.withAlpha(0.95f));
    g.drawEllipse(cx - r + 1.2f, cy - r + 1.2f, (r - 1.2f) * 2.0f, (r - 1.2f) * 2.0f, 2.0f);

    // Fine perimeter marks and the printed scale from the real parameter range.
    for (int i = 0; i <= 30; ++i) {
        const float a = start + (end - start) * (float(i) / 30.0f);
        const float inner = r * (i % 3 == 0 ? 0.88f : 0.92f);
        const float outer = r * 0.98f;
        g.setColour(i % 3 == 0 ? gold : gold.withAlpha(0.48f));
        g.drawLine(cx + std::sin(a) * inner, cy - std::cos(a) * inner,
                   cx + std::sin(a) * outer, cy - std::cos(a) * outer,
                   i % 3 == 0 ? 1.55f : 0.8f);
    }

    const auto tickTokens = juce::StringArray::fromTokens(s.getProperties()["ticks"].toString(), "|", "");
    const float tickFont = width < 100 ? 8.5f : (width < 130 ? 9.5f : 11.0f);
    g.setFont(serif(tickFont));
    for (const auto& item : tickTokens) {
        const auto value = item.upToFirstOccurrenceOf("=", false, false).getDoubleValue();
        const auto text = item.fromFirstOccurrenceOf("=", false, false);
        const float a = start + (float) s.valueToProportionOfLength(value) * (end - start);
        const float dx = std::sin(a), dy = -std::cos(a);
        const float labelRadius = r + (width < 100 ? 4.0f : 15.0f);
        const float labelW = width < 100 ? 21.0f : 36.0f;
        const float labelH = width < 100 ? 10.0f : 13.0f;
        g.setColour(gold);
        g.drawText(text, juce::Rectangle<float>(labelW, labelH).withCentre(
            { cx + dx * labelRadius, cy + dy * (labelRadius - 2.0f) }), juce::Justification::centred, false);
    }

    // Brushed brass knob cap.
    g.setGradientFill(juce::ColourGradient(juce::Colour(0xffffe2aa), cx - faceR * 0.72f, cy - faceR * 0.78f,
                                           juce::Colour(0xff80501f), cx + faceR, cy + faceR, false));
    g.fillEllipse(cx - faceR, cy - faceR, faceR * 2.0f, faceR * 2.0f);
    g.setColour(juce::Colour(0xffffe1a2).withAlpha(0.7f));
    g.drawEllipse(cx - faceR + 1.0f, cy - faceR + 1.0f, faceR * 2.0f - 2.0f, faceR * 2.0f - 2.0f, 1.0f);
    g.setColour(juce::Colours::white.withAlpha(0.11f));
    for (float k = faceR * 0.18f; k < faceR * 0.92f; k += 3.0f)
        g.drawLine(cx - k, cy - k * 0.28f, cx + k, cy - k * 0.28f, 0.45f);

    const float a = start + pos * (end - start);
    g.setColour(juce::Colour(0xff493018));
    g.drawLine(cx + std::sin(a) * faceR * 0.18f, cy - std::cos(a) * faceR * 0.18f,
               cx + std::sin(a) * faceR * 0.88f, cy - std::cos(a) * faceR * 0.88f, 5.0f);
    g.setColour(cream);
    g.drawLine(cx + std::sin(a) * faceR * 0.22f, cy - std::cos(a) * faceR * 0.22f,
               cx + std::sin(a) * faceR * 0.88f, cy - std::cos(a) * faceR * 0.88f, 2.0f);
    g.setColour(juce::Colours::white.withAlpha(0.2f));
    g.fillEllipse(cx - faceR * 0.08f, cy - faceR * 0.08f, faceR * 0.16f, faceR * 0.16f);
}

void DrowzyLook::drawToggleButton(juce::Graphics& g, juce::ToggleButton& b, bool highlighted, bool) {
    const bool topMeansOn = (bool) b.getProperties()["topMeansOn"];
    const bool topSelected = topMeansOn ? b.getToggleState() : !b.getToggleState();
    const float w = (float) b.getWidth();
    const float h = (float) b.getHeight();

    // The dedicated bypass control gets a guarded pushbutton appearance.
    // Do not infer this from dimensions: Makeup Auto/Manual is also wide and shallow.
    const bool isBypassButton = b.getProperties()["top"].toString() == "BYPASS";
    if (isBypassButton) {
        const float cy = h * 0.5f;
        const float d = juce::jmin(43.0f, h * 0.66f);
        g.setColour(juce::Colours::black.withAlpha(0.5f));
        g.fillEllipse(7.0f, cy - d * 0.5f + 2.0f, d, d);
        g.setGradientFill(juce::ColourGradient(goldLight, 7.0f, cy - d * 0.5f,
                                               brassDark, 7.0f + d, cy + d * 0.5f, false));
        g.fillEllipse(7.0f, cy - d * 0.5f, d, d);
        g.setColour(panelDeep);
        g.fillEllipse(13.0f, cy - d * 0.5f + 6.0f, d - 12.0f, d - 12.0f);
        g.setColour(topSelected ? redPeak : gold);
        g.fillEllipse(18.0f, cy - d * 0.5f + 11.0f, d - 22.0f, d - 22.0f);
        g.setFont(serif(12.0f));
        g.setColour(topSelected ? redPeak : goldLight);
        g.drawText(b.getProperties()["top"].toString(), (int) d + 20, 4, b.getWidth() - (int) d - 22, 18,
                   juce::Justification::centredLeft, false);
        g.setColour(topSelected ? cream.withAlpha(0.55f) : cream);
        g.drawText(b.getProperties()["bottom"].toString(), (int) d + 20, h - 22, b.getWidth() - (int) d - 22, 18,
                   juce::Justification::centredLeft, false);
        return;
    }

    const float cx = w * 0.5f;
    const float topTextH = juce::jmin(18.0f, h * 0.22f);
    const float bottomTextY = h - topTextH;
    const float trackTop = topTextH + 2.0f;
    const float trackBottom = bottomTextY - 2.0f;
    const float trackH = juce::jmax(12.0f, trackBottom - trackTop);
    const float cy = trackTop + trackH * 0.5f;
    const float travel = juce::jmax(4.0f, trackH * 0.28f);
    const float tipY = topSelected ? cy - travel : cy + travel;

    g.setFont(serif(w < 65.0f ? 8.5f : 10.5f));
    g.setColour(topSelected ? cream : gold.withAlpha(0.55f));
    g.drawText(b.getProperties()["top"].toString(), 0, 0, b.getWidth(), (int) topTextH,
               juce::Justification::centred, false);
    g.setColour(topSelected ? gold.withAlpha(0.55f) : cream);
    g.drawText(b.getProperties()["bottom"].toString(), 0, (int) bottomTextY, b.getWidth(), (int) topTextH,
               juce::Justification::centred, false);

    const float socketW = juce::jmin(25.0f, w * 0.4f);
    const float socketH = juce::jmin(trackH * 0.78f, 64.0f);
    g.setColour(juce::Colours::black.withAlpha(0.55f));
    g.fillRoundedRectangle(cx - socketW * 0.5f, cy - socketH * 0.5f + 2.0f, socketW, socketH, socketW * 0.5f);
    g.setGradientFill(juce::ColourGradient(juce::Colour(0xff55504a), cx - socketW * 0.5f, cy - socketH * 0.5f,
                                           panelDeep, cx + socketW * 0.5f, cy + socketH * 0.5f, false));
    g.fillRoundedRectangle(cx - socketW * 0.5f, cy - socketH * 0.5f, socketW, socketH, socketW * 0.5f);
    g.setColour(brassDark);
    g.drawRoundedRectangle(cx - socketW * 0.5f, cy - socketH * 0.5f, socketW, socketH, socketW * 0.5f, 1.2f);
    g.setColour(brass);
    g.drawLine(cx, cy, cx, tipY, juce::jmax(4.0f, w * 0.065f));
    g.setGradientFill(juce::ColourGradient(goldLight, cx - 5.0f, tipY - 5.0f,
                                           brassDark, cx + 5.0f, tipY + 5.0f, false));
    g.fillEllipse(cx - 5.0f, tipY - 5.0f, 10.0f, 10.0f);
    if (highlighted) {
        g.setColour(juce::Colours::white.withAlpha(0.35f));
        g.drawEllipse(cx - 7.0f, tipY - 7.0f, 14.0f, 14.0f, 1.0f);
    }
}

float VuMeter::position(float db) const {
    static constexpr float dbPoints[] { -60.0f, -40.0f, -20.0f, -10.0f, -7.0f, -3.0f, 0.0f };
    static constexpr float posPoints[] { 0.0f, 0.17f, 0.39f, 0.58f, 0.69f, 0.84f, 1.0f };
    if (db <= dbPoints[0]) return 0.0f;
    for (int i = 1; i < 7; ++i)
        if (db <= dbPoints[i]) return juce::jmap(db, dbPoints[i - 1], dbPoints[i], posPoints[i - 1], posPoints[i]);
    return 1.0f;
}

void VuMeter::setLevel(float linear) {
    const float target = juce::jlimit(-60.0f, 0.0f, dbOf(linear));
    shownDb = target > shownDb ? target : juce::jmax(target, shownDb - 0.65f);
    repaint();
}

void VuMeter::paint(juce::Graphics& g) {
    const auto area = getLocalBounds().toFloat();
    drawMetalPanel(g, area, 7.0f);
    const auto face = area.reduced(12.0f, 10.0f);
    g.setGradientFill(juce::ColourGradient(juce::Colour(0xffc9e2ff), face.getCentreX(), face.getY(),
                                           blueDeep, face.getCentreX(), face.getBottom(), false));
    g.fillRoundedRectangle(face, 4.0f);
    g.setColour(juce::Colour(0xffe9f4ff).withAlpha(0.22f));
    g.drawRoundedRectangle(face.reduced(2.0f), 3.0f, 1.0f);

    const float cx = face.getCentreX();
    const float pivotY = face.getBottom() + face.getHeight() * 0.34f;
    const float radius = juce::jmin(face.getWidth() * 0.52f, face.getHeight() * 1.12f);
    auto angle = [](float p) { return -1.12f + 2.24f * p; };
    auto point = [cx, pivotY](float a, float r) {
        return juce::Point<float>(cx + std::sin(a) * r, pivotY - std::cos(a) * r);
    };

    juce::Path arc;
    arc.addCentredArc(cx, pivotY, radius, radius, 0.0f, angle(0.0f), angle(1.0f), true);
    g.setColour(juce::Colour(0xff10284b));
    g.strokePath(arc, juce::PathStrokeType(2.0f));

    // Red overload zone at the far right of the meter scale.
    juce::Path redZone;
    redZone.addCentredArc(cx, pivotY, radius - 5.0f, radius - 5.0f, 0.0f, angle(0.88f), angle(1.0f), true);
    g.setColour(redPeak.withAlpha(0.95f));
    g.strokePath(redZone, juce::PathStrokeType(8.0f));

    static constexpr float marks[] { -60.0f, -40.0f, -20.0f, -10.0f, -7.0f, -3.0f, 0.0f };
    g.setFont(serif(17.0f));
    g.setColour(juce::Colour(0xff10284b));
    for (float mark : marks) {
        const float a = angle(position(mark));
        g.drawLine({ point(a, radius - 7.0f), point(a, radius + 8.0f) }, mark >= -3.0f ? 2.5f : 1.7f);
        const auto labelPos = point(a, radius - 25.0f);
        g.drawText(juce::String((int) mark), juce::Rectangle<float>(44.0f, 20.0f).withCentre(labelPos),
                   juce::Justification::centred, false);
    }

    const float needleAngle = angle(position(shownDb));
    g.setColour(juce::Colours::black.withAlpha(0.5f));
    g.drawLine({ point(needleAngle, 14.0f).translated(1.5f, 1.5f), point(needleAngle, radius - 2.0f).translated(1.5f, 1.5f) }, 4.5f);
    g.setColour(juce::Colour(0xff14213b));
    g.drawLine({ point(needleAngle, 14.0f), point(needleAngle, radius - 2.0f) }, 3.0f);
    g.setColour(goldLight);
    g.fillEllipse(cx - 6.0f, pivotY - 6.0f, 12.0f, 12.0f);
    g.setColour(brassDark);
    g.drawEllipse(cx - 6.0f, pivotY - 6.0f, 12.0f, 12.0f, 1.0f);

    g.setColour(juce::Colour(0xff10284b));
    g.setFont(serif(20.0f));
    g.drawText(caption, face.withTop(face.getBottom() - 37.0f), juce::Justification::centred, false);
    g.setFont(serif(13.0f));
    g.drawText(juce::String(shownDb, 1) + " dB", face.withTop(face.getBottom() - 18.0f),
               juce::Justification::centred, false);
}

DrowzyEditor::DrowzyEditor(DrowzyProcessor& p) : juce::AudioProcessorEditor(p), proc(p) {
    setLookAndFeel(&look);
    addAndMakeVisible(content);
    content.setBounds(0, 0, kW, kH);

    // Header and large analogue meters.
    content.addAndMakeVisible(inputMeter);
    content.addAndMakeVisible(outputMeter);
    inputMeter.setBounds(300, 135, 430, 245);
    outputMeter.setBounds(790, 135, 430, 245);

    // Input / output gain controls.
    addKnob(dz::InputGain, { 78, 205, 190, 170 }, "INPUT", "-24=-24|-12=-12|0=0|12=+12");
    addKnob(dz::Makeup, { 1268, 205, 190, 170 }, "OUTPUT", "-12=-12|0=0|12=+12");
    addSwitch(dz::MakeupAuto, { 1307, 390, 112, 64 }, "MAKEUP MODE", "Auto", "Manual", true);

    // Main VCA section. The original parameter IDs and APVTS attachments remain unchanged.
    addSwitch(dz::Topology, { 87, 505, 132, 110 }, "TOPOLOGY", "F-FWD", "F-BACK", false);
    addKnob(dz::Threshold, { 265, 465, 150, 170 }, "THRESHOLD", "-40=-40|-30=-30|-20=-20|-10=-10|0=0|10=+10");
    addKnob(dz::Ratio, { 445, 465, 150, 170 }, "RATIO", "1=1:1|2=2:1|4=4:1|8=8:1|20=20:1");
    addKnob(dz::Attack, { 625, 465, 150, 170 }, "ATTACK", "0.1=0.1|1=1|3=3|10=10|30=30|100=100");
    addKnob(dz::Release, { 805, 465, 150, 170 }, "RELEASE", "10=10|50=50|150=150|500=500|2000=2000");
    addKnob(dz::Knee, { 985, 465, 150, 170 }, "KNEE", "0=Hard|1=Med|2=Soft");
    addKnob(dz::Curve, { 1155, 490, 116, 135 }, "CURVE", "0=Clean|1=Vint|2=Punch|3=Limit");
    addSwitch(dz::AutoRelease, { 1135, 625, 86, 62 }, "AUTO RELEASE", "On", "Off", true);
    addSwitch(dz::Lookahead, { 1225, 625, 86, 62 }, "LOOKAHEAD", "On", "Off", true);

    // Saturation: drive and automatic/manual mode, plus the independent PRE and POST controls.
    addSwitch(dz::SatAuto, { 88, 772, 78, 116 }, "DRIVE MODE", "Auto", "Manual", true);
    addKnob(dz::Drive, { 174, 752, 137, 153 }, "DRIVE", "0=MIN|100=MAX");
    addSwitch(dz::PreOn, { 318, 753, 48, 76 }, "PRE", "On", "Off", true);
    addSwitch(dz::PreModel, { 368, 753, 52, 76 }, "", "Tape", "Tube", false);
    addKnob(dz::PreAmount, { 425, 748, 92, 85 }, "PRE AMT");
    addSwitch(dz::PostOn, { 318, 836, 48, 76 }, "POST", "On", "Off", true);
    addSwitch(dz::PostModel, { 368, 836, 52, 76 }, "", "Tape", "Tube", false);
    addKnob(dz::PostAmount, { 425, 824, 92, 85 }, "POST AMT");

    addKnob(dz::Mix, { 554, 750, 137, 155 }, "MIX", "0=0%|50=50|100=100%");

    // Sidechain: all three switches and both continuous controls remain available.
    addSwitch(dz::ScHpf, { 735, 760, 63, 111 }, "HPF", "On", "Off", true);
    addSwitch(dz::ScLpf, { 800, 760, 63, 111 }, "LPF", "On", "Off", true);
    addSwitch(dz::Listen, { 865, 760, 63, 111 }, "LISTEN", "On", "Off", true);
    addKnob(dz::Blend, { 932, 754, 77, 147 }, "SC BLEND", "0=INT|100=EXT");
    addKnob(dz::ScGain, { 1014, 754, 77, 147 }, "SC GAIN", "-24=-24|0=0|24=+24");

    addSwitch(dz::DualMono, { 1116, 760, 98, 121 }, "LINK", "Stereo", "Dual", false);
    addSwitch(dz::MidSide, { 1240, 760, 98, 121 }, "M/S", "Stereo", "Mid/Side", false);

    // Oversampling remains a manual UI-only control, outside APVTS and host automation.
    osKnob.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    osKnob.setTextBoxStyle(juce::Slider::NoTextBox, true, 0, 0);
    osKnob.setRange(0.0, 8.0, 1.0);
    osKnob.setRotaryParameters(3.77f, 8.8f, true);
    auto applyOs = [this] {
        const int index = juce::jlimit(0, 8, (int) std::lround(osKnob.getValue()));
        proc.setOversampling(dz::kOsFactors[index]);
        content.repaint(1350, 735, 120, 180);
    };
    osKnob.onValueChange = [this, applyOs] { if (!osKnob.isMouseButtonDown()) applyOs(); };
    osKnob.onDragEnd = applyOs;
    osKnob.setBounds(1370, 740, 90, 100);
    osKnob.setVisible(false);
    content.addChildComponent(osKnob); // invisible state carrier; the arrows are the visible controls

    osDownButton.setTooltip("Reducir oversampling");
    osUpButton.setTooltip("Aumentar oversampling");
    osDownButton.onClick = [this] { stepOversampling(-1); };
    osUpButton.onClick = [this] { stepOversampling(1); };
    osDownButton.setBounds(1372, 831, 42, 43);
    osUpButton.setBounds(1421, 831, 42, 43);
    content.addAndMakeVisible(osDownButton);
    content.addAndMakeVisible(osUpButton);

    // Presets and scale remain available in a compact header strip.
    presetBox.addItem("Drowzy Vintage - Default", 1);
    presetBox.addItem("Neutral - Clean", 2);
    presetBox.setTextWhenNothingSelected("Factory preset");
    presetBox.onChange = [this] { if (presetBox.getSelectedId() > 0) proc.applyFactoryPreset(presetBox.getSelectedId() == 2); };
    presetBox.setBounds(1140, 82, 168, 25);
    saveButton.setTooltip("Guardar preset");
    loadButton.setTooltip("Cargar preset");
    saveButton.onClick = [this] { savePreset(); };
    loadButton.onClick = [this] { loadPreset(); };
    saveButton.setBounds(1314, 82, 40, 25);
    loadButton.setBounds(1359, 82, 40, 25);
    for (int pct = 25; pct <= 200; pct += 25) scaleBox.addItem(juce::String(pct) + " %", pct);
    scaleBox.onChange = [this] { setScale(scaleBox.getSelectedId()); };
    scaleBox.setBounds(1404, 82, 61, 25);
    for (auto* c : std::initializer_list<juce::Component*> { &presetBox, &saveButton, &loadButton, &scaleBox })
        content.addAndMakeVisible(c);

    // Bypass retains its original APVTS ButtonAttachment.
    addSwitch(dz::Bypass, { 1320, 945, 130, 62 }, "", "BYPASS", "ACTIVE", true);

    setScale(proc.uiScale.load());
    startTimerHz(30);
}

DrowzyEditor::~DrowzyEditor() {
    stopTimer();
    setLookAndFeel(nullptr);
}

void DrowzyEditor::addKnob(int pid, juce::Rectangle<int> area, const juce::String& name, const juce::String& ticks) {
    auto s = std::make_unique<juce::Slider>(juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::TextBoxBelow);
    const bool compact = area.getWidth() < 105;
    s->setTextBoxStyle(juce::Slider::TextBoxBelow, false, compact ? 66 : 86, compact ? 13 : 16);
    s->setRotaryParameters(3.77f, 8.8f, true);
    s->getProperties().set("ticks", ticks);
    s->setBounds(area);
    content.addAndMakeVisible(*s);
    sliderLinks.push_back(std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        proc.apvts, dz::kParams[pid].id, *s));
    if (name.isNotEmpty())
        labels.push_back({ name, { area.getX() - 12, area.getY() - 18, area.getWidth() + 24, 15 }, compact ? 10.0f : 14.0f });
    knobs[(size_t) pid] = s.get();
    sliders.push_back(std::move(s));
}

void DrowzyEditor::addSwitch(int pid, juce::Rectangle<int> area, const juce::String& name,
                             const juce::String& top, const juce::String& bottom, bool topMeansOn) {
    auto b = std::make_unique<juce::ToggleButton>();
    b->getProperties().set("top", top);
    b->getProperties().set("bottom", bottom);
    b->getProperties().set("topMeansOn", topMeansOn);
    b->setBounds(area);
    content.addAndMakeVisible(*b);
    buttonLinks.push_back(std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(
        proc.apvts, dz::kParams[pid].id, *b));
    if (name.isNotEmpty())
        labels.push_back({ name, { area.getX() - 8, area.getY() - 20, area.getWidth() + 16, 17 }, area.getWidth() < 65 ? 9.0f : 11.5f });
    switches.push_back(std::move(b));
}

void DrowzyEditor::paintPanel(juce::Graphics& g) {
    g.fillAll(panelDeep);

    // Walnut side cheeks: layered grain, warm highlights and darker edges.
    for (int side = 0; side < 2; ++side) {
        const float x = side == 0 ? 0.0f : (float) kW - 64.0f;
        const juce::ColourGradient wood(juce::Colour(0xffb77a3b), x, 0.0f,
                                        juce::Colour(0xff432514), x + 64.0f, 0.0f, false);
        g.setGradientFill(wood);
        g.fillRect(x, 0.0f, 64.0f, (float) kH);
        for (int i = 0; i < 18; ++i) {
            const float gx = x + 4.0f + (float) i * 3.2f;
            g.setColour((i % 3 == 0 ? goldLight : juce::Colours::black).withAlpha(i % 3 == 0 ? 0.11f : 0.16f));
            g.drawLine(gx, 4.0f, gx + (float) (i % 4 - 1) * 2.0f, (float) kH - 4.0f, i % 4 == 0 ? 1.6f : 0.8f);
        }
        g.setColour(juce::Colours::black.withAlpha(0.38f));
        g.drawRect((int) x + 2, 5, 60, kH - 10, 2);
    }

    // Main blackened steel face and fine horizontal brushed finish.
    const juce::Rectangle<float> face(64.0f, 7.0f, (float) kW - 128.0f, (float) kH - 14.0f);
    g.setGradientFill(juce::ColourGradient(juce::Colour(0xff20232a), face.getX(), face.getY(),
                                           juce::Colour(0xff080b11), face.getRight(), face.getBottom(), false));
    g.fillRoundedRectangle(face, 8.0f);
    g.setColour(gold.withAlpha(0.72f));
    g.drawRoundedRectangle(face, 8.0f, 1.6f);
    g.setColour(juce::Colours::white.withAlpha(0.025f));
    for (int y = 13; y < kH - 12; y += 4)
        g.drawHorizontalLine(y, 68.0f, (float) kW - 68.0f);

    // Header plate and section dividers.
    drawMetalPanel(g, { 72.0f, 14.0f, 1392.0f, 100.0f }, 5.0f);
    g.setColour(gold.withAlpha(0.75f));
    g.drawLine(76.0f, 119.0f, 1460.0f, 119.0f, 1.5f);
    g.drawLine(76.0f, 408.0f, 1460.0f, 408.0f, 1.2f);
    g.drawLine(76.0f, 698.0f, 1460.0f, 698.0f, 1.2f);
    g.drawLine(76.0f, 925.0f, 1460.0f, 925.0f, 1.4f);

    // Main compression strip, lower feature groups and inset meter surround.
    drawMetalPanel(g, { 72.0f, 421.0f, 1392.0f, 265.0f }, 6.0f);
    drawMetalPanel(g, { 72.0f, 710.0f, 455.0f, 202.0f }, 5.0f);
    drawMetalPanel(g, { 536.0f, 710.0f, 181.0f, 202.0f }, 5.0f);
    drawMetalPanel(g, { 726.0f, 710.0f, 371.0f, 202.0f }, 5.0f);
    drawMetalPanel(g, { 1106.0f, 710.0f, 124.0f, 202.0f }, 5.0f);
    drawMetalPanel(g, { 1237.0f, 710.0f, 124.0f, 202.0f }, 5.0f);
    drawMetalPanel(g, { 1368.0f, 710.0f, 96.0f, 202.0f }, 5.0f);

    // Wood/steel fasteners around the chassis.
    for (float x : { 91.0f, 1445.0f })
        for (float y : { 36.0f, 988.0f }) screw(g, x, y, 12.0f);
    screw(g, 775.0f, 394.0f, 10.0f);
    screw(g, 761.0f, 950.0f, 9.0f);

    // Brand header.
    g.setColour(goldLight);
    g.setFont(juce::Font(juce::FontOptions("Segoe Script", 47.0f, juce::Font::bold | juce::Font::italic)));
    g.drawText("Drowzy", 102, 20, 250, 55, juce::Justification::centred, false);
    g.setFont(serif(16.0f, juce::Font::italic));
    g.drawText("The Producer", 135, 70, 185, 22, juce::Justification::centred, false);
    g.setColour(gold);
    g.drawLine(375.0f, 61.0f, 445.0f, 61.0f, 2.0f);
    g.drawLine(1084.0f, 61.0f, 1154.0f, 61.0f, 2.0f);
    g.setFont(serif(36.0f));
    g.drawText("Drowzy Vintage VCA Comp", 450, 28, 630, 49, juce::Justification::centred, false);
    g.setFont(serif(17.0f));
    g.drawText("VCA COMPRESSOR", 1190, 25, 260, 25, juce::Justification::centred, false);
    g.setFont(serif(15.0f));
    g.drawText("FULL EDITION", 1190, 50, 260, 22, juce::Justification::centred, false);

    // Meter frame and center gain-reduction mini indicator.
    drawMetalPanel(g, { 286.0f, 126.0f, 948.0f, 266.0f }, 8.0f);
    g.setColour(gold.withAlpha(0.8f));
    g.drawLine(738.0f, 385.0f, 798.0f, 385.0f, 2.0f);
    g.setFont(serif(11.5f));
    g.setColour(goldLight);
    g.drawText("GAIN REDUCTION", 610, 382, 150, 16, juce::Justification::centredRight, false);
    const juce::Rectangle<float> grBox(770.0f, 384.0f, 120.0f, 9.0f);
    g.setColour(panelDeep);
    g.fillRoundedRectangle(grBox, 3.0f);
    g.setColour(brassDark);
    g.drawRoundedRectangle(grBox, 3.0f, 0.8f);
    const float grAmount = juce::jlimit(0.0f, 1.0f, grDisplayDb / 24.0f);
    if (grAmount > 0.001f) {
        g.setGradientFill(juce::ColourGradient(juce::Colour(0xffe65a50), grBox.getX(), grBox.getY(),
                                               redPeak, grBox.getRight(), grBox.getBottom(), false));
        g.fillRoundedRectangle(grBox.withWidth(grBox.getWidth() * grAmount), 3.0f);
    }
    g.setFont(serif(10.0f));
    g.setColour(cream);
    g.drawText(juce::String(grDisplayDb, 1) + " dB" + (grSplit ? " L/R" : ""), 895, 380, 68, 16,
               juce::Justification::centredLeft, false);

    // Main strip section titles and labels.
    g.setColour(gold);
    g.setFont(serif(16.0f));
    g.drawText("SATURATION", 86, 712, 425, 17, juce::Justification::centred, false);
    g.drawText("MIX", 545, 712, 164, 17, juce::Justification::centred, false);
    g.drawText("SIDECHAIN", 736, 712, 351, 17, juce::Justification::centred, false);
    g.drawText("LINK", 1110, 712, 116, 17, juce::Justification::centred, false);
    g.drawText("M/S", 1241, 712, 116, 17, juce::Justification::centred, false);
    g.drawText("OVERSAMPLING", 1369, 712, 94, 17, juce::Justification::centred, false);

    // Draw labels declared alongside each attached control.
    for (const auto& l : labels) {
        g.setColour(goldLight);
        g.setFont(serif(l.size));
        g.drawText(l.text, l.area, juce::Justification::centred, false);
    }

    // Oversampling screen and CPU readout; the factor itself comes from the processor.
    const juce::Rectangle<float> lcd(1377.0f, 752.0f, 78.0f, 57.0f);
    g.setColour(juce::Colours::black.withAlpha(0.8f));
    g.fillRoundedRectangle(lcd.translated(1.5f, 2.0f), 5.0f);
    g.setGradientFill(juce::ColourGradient(juce::Colour(0xff07152c), lcd.getX(), lcd.getY(),
                                           juce::Colour(0xff02060e), lcd.getRight(), lcd.getBottom(), false));
    g.fillRoundedRectangle(lcd, 5.0f);
    g.setColour(electric.withAlpha(0.7f));
    g.drawRoundedRectangle(lcd, 5.0f, 1.2f);
    g.setColour(electric.withAlpha(0.18f));
    g.fillRoundedRectangle(lcd.expanded(2.0f), 6.0f);
    g.setColour(juce::Colour(0xff8bcaff));
    g.setFont(juce::Font(juce::FontOptions("Consolas", 34.0f, juce::Font::bold)));
    g.drawText(juce::String(proc.getOversampling()) + "x", lcd, juce::Justification::centred, false);

    const float load = proc.cpuLoad.load();
    g.setFont(serif(10.0f));
    g.setColour(load > 0.9f ? juce::Colours::orangered : gold);
    g.drawText(juce::String("CPU ") + juce::String(juce::roundToInt(load * 100.0f)) + "%", 1369, 886, 94, 15,
               juce::Justification::centred, false);

    // Footer indicators and product signature.
    auto on = [this](int pid) {
        return proc.apvts.getRawParameterValue(dz::kParams[pid].id)->load() > 0.5f;
    };
    led(g, 123.0f, 977.0f, !on(dz::Bypass), juce::Colour(0xffffa329), 8.0f);
    g.setFont(serif(18.0f));
    g.setColour(goldLight);
    g.drawText("POWER", 145, 958, 105, 35, juce::Justification::centredLeft, false);
    led(g, 1163.0f, 977.0f, protectHold > 0.0f, redPeak, 6.0f);
    g.setFont(serif(10.0f));
    g.setColour(gold);
    g.drawText("PROTECT", 1176, 968, 75, 18, juce::Justification::centredLeft, false);
    g.setFont(juce::Font(juce::FontOptions("Georgia", 17.0f, juce::Font::plain)));
    g.setColour(gold);
    g.drawText("D R O W Z Y   T H E   P R O D U C E R", 460, 954, 590, 42, juce::Justification::centred, false);

    const juce::String mode = juce::String(on(dz::Topology) ? "FEED-BACK" : "FEED-FWD") + "  |  "
        + (on(dz::MidSide) ? "MID/SIDE" : on(dz::DualMono) ? "DUAL MONO" : "STEREO LINK");
    g.setFont(serif(9.5f));
    g.setColour(gold.withAlpha(0.75f));
    g.drawText(mode, 1010, 986, 280, 16, juce::Justification::centred, false);
}

void DrowzyEditor::timerCallback() {
    const float in = proc.meterIn.exchange(0.0f);
    const float out = proc.meterOut.exchange(0.0f);
    const float g0 = proc.meterGr0.exchange(0.0f);
    const float g1 = proc.meterGr1.exchange(0.0f);
    const float prot = proc.meterProtect.exchange(0.0f);

    protectHold = prot > 0.01f ? 1.0f : juce::jmax(0.0f, protectHold - 0.07f);
    inputMeter.setLevel(in);
    outputMeter.setLevel(out);
    grDisplayDb = juce::jmax(g0, g1);
    grSplit = proc.apvts.getRawParameterValue("mid_side")->load() > 0.5f
           || proc.apvts.getRawParameterValue("stereo_link")->load() > 0.5f;

    const bool autoRel = proc.apvts.getRawParameterValue("auto_release")->load() > 0.5f;
    if (auto* s = knobs[dz::Release]; s != nullptr && autoRel != autoReleaseShown) {
        autoReleaseShown = autoRel;
        s->setAlpha(autoRel ? 0.35f : 1.0f);
        s->textFromValueFunction = [autoRel](double v) {
            return autoRel ? juce::String("AUTO") : juce::String(juce::roundToInt(v)) + " ms";
        };
        s->updateText();
    }

    if (!osKnob.isMouseButtonDown()) {
        for (int i = 0; i < 9; ++i)
            if (dz::kOsFactors[i] == proc.getOversampling())
                osKnob.setValue((double) i, juce::dontSendNotification);
    }
    if (scaleBox.getSelectedId() != proc.uiScale.load())
        setScale(proc.uiScale.load());

    content.repaint(275, 125, 965, 275);
    content.repaint(610, 378, 365, 28);
    content.repaint(72, 930, 1392, 85);
    content.repaint(1365, 744, 100, 165);
}

void DrowzyEditor::stepOversampling(int direction) {
    int current = 0;
    for (int i = 0; i < 9; ++i)
        if (dz::kOsFactors[i] == proc.getOversampling()) {
            current = i;
            break;
        }
    const int next = juce::jlimit(0, 8, current + (direction < 0 ? -1 : 1));
    osKnob.setValue((double) next, juce::sendNotificationSync);
}

void DrowzyEditor::setScale(int percent) {
    percent = juce::jlimit(25, 200, percent);
    proc.uiScale = percent;
    scaleBox.setSelectedId(percent, juce::dontSendNotification);
    const float s = percent / 100.0f;
    content.setTransform(juce::AffineTransform::scale(s));
    setSize(juce::roundToInt(kW * s), juce::roundToInt(kH * s));
}

void DrowzyEditor::showScaleMenu() {
    juce::PopupMenu menu;
    for (int pct = 25; pct <= 200; pct += 25)
        menu.addItem(pct, juce::String(pct) + " %" + (pct < 75 ? " (texto poco legible)" : ""), true,
                     pct == proc.uiScale.load());
    menu.showMenuAsync(juce::PopupMenu::Options(), [safe = juce::Component::SafePointer<DrowzyEditor>(this)](int result) {
        if (safe != nullptr && result > 0)
            safe->setScale(result);
    });
}

void DrowzyEditor::savePreset() {
    chooser = std::make_unique<juce::FileChooser>("Guardar preset", juce::File(), "*.drowzy");
    chooser->launchAsync(juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles
                             | juce::FileBrowserComponent::warnAboutOverwriting,
                         [this](const juce::FileChooser& fc) {
        const auto file = fc.getResult();
        if (file == juce::File())
            return;
        if (auto xml = proc.copyFullState().createXml())
            file.withFileExtension("drowzy").replaceWithText(xml->toString());
    });
}

void DrowzyEditor::loadPreset() {
    chooser = std::make_unique<juce::FileChooser>("Cargar preset", juce::File(), "*.drowzy");
    chooser->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                         [this](const juce::FileChooser& fc) {
        const auto file = fc.getResult();
        if (!file.existsAsFile())
            return;
        if (auto xml = juce::parseXML(file))
            proc.restoreFullState(juce::ValueTree::fromXml(*xml));
    });
}
