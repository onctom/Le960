#include "PluginEditor.h"
#include "PluginProcessor.h"

#include <juce_gui_basics/juce_gui_basics.h>

#include <iostream>

int main (int argc, char* argv[])
{
    juce::ScopedJuceInitialiser_GUI juceInit;

    const auto output = juce::File::getCurrentWorkingDirectory().getChildFile (
        argc > 1 ? argv[1] : "docs/le960-panel.png");
    const auto width = argc > 2 ? juce::jmax (750, juce::String (argv[2]).getIntValue())
                                : le960::Le960Panel::designWidth;
    const auto height = argc > 3 ? juce::jmax (395, juce::String (argv[3]).getIntValue())
                                 : width * le960::Le960Panel::designHeight / le960::Le960Panel::designWidth;

    le960::Le960AudioProcessor processor;
    processor.prepareToPlay (48000.0, 512);
    std::unique_ptr<juce::AudioProcessorEditor> editor (processor.createEditor());
    editor->setSize (width, height);
    editor->setVisible (true);

    juce::Image image (juce::Image::ARGB, width, height, true);
    {
        juce::Graphics g (image);
        editor->paintEntireComponent (g, true);
    }

    output.getParentDirectory().createDirectory();
    if (auto stream = std::unique_ptr<juce::FileOutputStream> (output.createOutputStream()))
    {
        juce::PNGImageFormat png;
        if (! png.writeImageToStream (image, *stream))
        {
            std::cerr << "Could not encode the preview.\n";
            return 1;
        }
    }
    else
    {
        std::cerr << "Could not open " << output.getFullPathName() << " for writing.\n";
        return 1;
    }

    editor.reset();
    processor.releaseResources();
    std::cout << "Rendered " << output.getFullPathName() << '\n';
    return 0;
}
