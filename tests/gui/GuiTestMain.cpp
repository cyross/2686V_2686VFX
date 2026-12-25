// 画面のテストの入口。
//
// 部品は JUCE のメッセージスレッドの上でしか作れないので、doctest を
// 回す前に JUCE を立ち上げておく。テストはこのスレッドで走るので、
// 束縛 (Attachment) は値の変化をその場で部品へ届ける。
#define DOCTEST_CONFIG_IMPLEMENT
#include "doctest/doctest.h"

#include <JuceHeader.h>

#include "Shared/Core/Io/ParamFile.h"

int main(int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI juce;

    // 使っている人のフォルダー (設定・プリセットの索引・起動時の色・MIDI の標準設定など) を
    // 読み書きしない。テストの実行ごとに別の置き場
    const auto pluginDir = juce::File::getSpecialLocation(juce::File::tempDirectory)
        .getChildFile("2686V-tests-" + juce::Uuid().toString());

    pluginDir.createDirectory();
    Io::pluginDirectoryForTests() = pluginDir;

    doctest::Context context;

    context.applyCommandLine(argc, argv);

    const int result = context.run();

    pluginDir.deleteRecursively();

    return result;
}
