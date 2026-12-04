// SAMPLER-MODUULI: samplepaneeli (oikea yläkulma, kun kerroksen generaattori on SAMPLE). Katso SampleGen.h.
#pragma once
#include <juce_gui_extra/juce_gui_extra.h>
#include "PluginEditor.h"

namespace ui
{
class SamplePanel : public juce::Component, public juce::FileDragAndDropTarget, public juce::SettableTooltipClient
{
public:
    explicit SamplePanel (Ctx& c) : ctx (c) {}
    void paint (juce::Graphics&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override { drag = -1; }
    bool isInterestedInFileDrag (const juce::StringArray& files) override;
    void filesDropped (const juce::StringArray& files, int, int) override;
    void fileDragEnter (const juce::StringArray&, int, int) override { dropHover = true; repaint(); }
    void fileDragExit (const juce::StringArray&) override { dropHover = false; repaint(); }
    std::function<void()> loaded;          // editori: päivitä kaikki
    std::function<void()> browse;          // editori: selain auki / kiinni
    std::function<float()> playMs;         // editori: ms valitun padin viimeisestä iskusta (-1 = ei soi)
    // lataa tiedosto padin kerrokseen ja kerro tulos tilarivillä (myös padiruudukon pudotus käyttää tätä)
    static void loadInto (Ctx& ctx, int pad, int layer, const juce::File& f);
    static bool isAudioFile (const juce::String& path);
    // kansion äänitiedostot luonnollisessa järjestyksessä (kick2 ennen kick10)
    static juce::Array<juce::File> audioFilesIn (const juce::File& dir);
    // mihin padin kerrokseen sample ladataan: valittu, jos se on SAMPLE; muuten padin ensimmäinen SAMPLE-kerros,
    // ensimmäinen tyhjä kerros tai valittu
    static int targetLayer (Ctx& ctx, int pad);
    // saman kansion seuraava (+1) tai edellinen (-1) sample nykyiseen kerrokseen
    void stepFile (int delta);

private:
    enum Btn { bLoad = 0, bZoom, bAuto, bListen, bPrev, bNext, bBrowse, bLofi, bCount };
    juce::Rectangle<int> wave() const { return { 8, 26, getWidth() - 16, 134 }; }
    juce::Rectangle<int> btn (int b) const;
    const ksamp::SampleData* data() const;
    // näkyvä alue lähdenäytteinä
    void viewRange (const ksamp::SampleData& d, double& a, double& b) const;
    double xToSample (float x, double a, double b) const;
    float sampleToX (double s, double a, double b) const;
    void markers (const ksamp::SampleData& d, double& st, double& en, double& sp) const;
    void chooseFile();

    Ctx& ctx;
    bool zoom = false, dropHover = false;
    int drag = -1;   // 0 = alku, 1 = loppu, 2 = jako
    std::unique_ptr<juce::FileChooser> chooser;
    // aaltomuodon välimuisti
    const ksamp::SampleData* cacheData = nullptr; double cacheA = -1, cacheB = -1; int cacheW = 0;
    std::vector<float> cacheMin, cacheMax;
};

// Samplejen selain (parametrialueella, avataan samplepaneelin BROWSE-napista tai Ctrl+B). Tiedoston valinta lataa sen
// nykyisen padin kerrokseen ja soittaa padin (koko kerrosketjun läpi); nuolinäppäimet selaavat.
class SampleBrowser : public juce::Component
{
public:
    explicit SampleBrowser (Ctx& c);
    ~SampleBrowser() override;
    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override;
    bool keyPressed (const juce::KeyPress&) override;
    void open();                            // avaa nykyisen samplen kansioon (tai viimeksi käytettyyn)
    std::function<void()> loaded, closed;

    // listat (ListBoxModel-toteutukset .cpp:ssä)
    struct Places; struct Files;
    void setDir (const juce::File& d, const juce::File& select = {});
    void pickFile (int row);
    void openRow (int row);
    void pickPlace (int row);
    void placeMenu (int row);
    void refreshPlaces();

    Ctx& ctx;
    juce::File dir;
    juce::Array<juce::File> entries;        // kansiot ensin, sitten äänitiedostot
    int numDirs = 0;
    std::vector<std::pair<juce::String, juce::File>> places;
    int numFixedPlaces = 0;
    bool autoPlay = true;
    juce::File current;                     // viimeksi ladattu

private:
    enum Btn { bUp = 0, bAdd, bAuto, bClose, bCount };
    juce::Rectangle<int> btn (int b) const;
    std::unique_ptr<Places> placesModel;
    std::unique_ptr<Files> filesModel;
    juce::ListBox placeList, fileList;
};
} // namespace ui
