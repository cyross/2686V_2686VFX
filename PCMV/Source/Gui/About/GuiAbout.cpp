#include "./GuiAbout.h"
#include "../../Core/Const/ConstPlugin.h"

#include "Shared/Core/Const/ConstGlobal.h"
#include "Shared/Gui/Const/GuiAboutValues.h"
#include "Shared/Gui/Const/GuiAboutText.h"
#include "Shared/Core/Editor/EditorGuiValues.h"

void GuiAbout::setup()
{
    // 0. App Icon
    iconImage.setup(*this);

    auto iconImg = juce::ImageCache::getFromMemory(
        AppIconAboutForAboutData::icon_png,
        AppIconAboutForAboutData::icon_pngSize
    );
    iconImage.setImage(iconImg);

    // 0.5 Family
    familyLabel.setup({ .parent = *this, .title = Global::Plugin::family, .color = GuiColor::AboutTab::Family });
    familyLabel.setFont(juce::Font(juce::FontOptions(AboutGuiValue::Family::fontSize)));
    familyLabel.setBorderSize(juce::BorderSize<int>(0));
    familyLabel.setJustificationType(juce::Justification::centredBottom);

    // 1. Plugin Name
    pluginNameLabel.setup({ .parent = *this, .title = Global::Plugin::name });
    pluginNameLabel.setFont(
        juce::Font(
            juce::FontOptions(
                AboutGuiValue::PluginName::fontFamily,
                AboutGuiValue::PluginName::fontSize,
                juce::Font::bold | juce::Font::italic
            )
        )
    );
    pluginNameLabel.setBorderSize(juce::BorderSize<int>(0));
    pluginNameLabel.setJustificationType(juce::Justification::centredTop);

    // 2. Version
    versionLabel.setup({ .parent = *this, .title = Global::Plugin::version });
    versionLabel.setFont(
        juce::Font(
            juce::FontOptions(
                AboutGuiValue::PluginVerion::fontSize
            )
        )
    );
    versionLabel.setJustificationType(juce::Justification::centred);

    // 3. Copyright
    copyrightLabel.setup({ .parent = *this, .title = Global::Plugin::author });
    copyrightLabel.setFont(
        juce::Font(
            juce::FontOptions(
                AboutGuiValue::PluginCioyright::fontSize
            )
        )
    );
    copyrightLabel.setJustificationType(juce::Justification::centred);

    // 3.5 マニュアルへの行き先
    manualLinkButton.setup({ .parent = *this, .title = AboutGuiText::Manual::navigate,
        .url = juce::URL(AboutGuiText::Manual::linkUrl.get()), .color = GuiColor::AboutTab::Link });
    manualLinkButton.setFont(
        juce::Font(
            juce::FontOptions(
                AboutGuiValue::ManualLink::fontSize
            )
        ), false, juce::Justification::centred);

    // 4. Logo (BinaryDataから読み込み)
    // ファイルパスではなく、メモリ(バイナリ)から読み込む
    // 名前空間: VstLogoForAboutData (CMakeで指定したもの)
    // 変数名: ファイル名のドットがアンダースコアになったもの (vst3_logo_png)
    vst3Logo.setup(*this);

    auto logoImg = juce::ImageCache::getFromMemory(
        VstLogoForAboutData::vst3_logo_png,
        VstLogoForAboutData::vst3_logo_pngSize
    );
    vst3Logo.setImage(logoImg);

    // 5. VST Trademark Notice (必須表記)
    vstGuidelineLabel.setup({ .parent = *this, .title = Global::About::Vst::notice });
    vstGuidelineLabel.setFont(
        juce::Font(
            juce::FontOptions(
                AboutGuiValue::VstNotice::fontSize
            )
        )
    );
    vstGuidelineLabel.setJustificationType(juce::Justification::centred);

    // --- GPLv3ライセンス表示 ---
    // 1. 通知テキスト
    gplNoticeLabel.setup({ .parent = *this, .title = Global::About::Gpl::notice });
    gplNoticeLabel.setFont(
        juce::Font(
            juce::FontOptions(
                AboutGuiValue::GplNotice::fontSize
            )
        )
    );
    gplNoticeLabel.setJustificationType(juce::Justification::centred);

    // 2. リンクボタン
    gplLinkButton.setup({ .parent = *this, .title = Global::About::Gpl::navigate, .url = juce::URL(Global::About::Gpl::linkUrl), .color = GuiColor::AboutTab::Link });
    gplLinkButton.setFont(
        juce::Font(
            juce::FontOptions(
                AboutGuiValue::GplLink::fontSize
            )
        ), false, juce::Justification::centred);
}

void GuiAbout::layout(juce::Rectangle<int> content)
{
    auto pageArea = content.withZeroOrigin();

    // タブの下辺とグループの見出しが詰まって見えるので、少しだけ離す。
    // ここで取るのは、上の withZeroOrigin() が渡された位置を捨てるため。
    pageArea.removeFromTop(EditorGuiValue::Group::gapFromTabBar);
    pageArea.removeFromTop(AboutGuiValue::Group::TitlePaddingTop);

    auto iconArea = pageArea.removeFromTop(AboutGuiValue::LogoImage::areaHeight); 
    iconImage.setBounds(iconArea.withSizeKeepingCentre(AboutGuiValue::LogoImage::imageSize, AboutGuiValue::LogoImage::imageSize));

    // Name & Ver
    familyLabel.setBounds(pageArea.removeFromTop(AboutGuiValue::Family::areaHeight));
    pageArea.removeFromTop(AboutGuiValue::PluginName::marginTop);
    pluginNameLabel.setBounds(pageArea.removeFromTop(AboutGuiValue::PluginName::areaHeight));
    versionLabel.setBounds(pageArea.removeFromTop(AboutGuiValue::PluginVerion::areaHeight));
    copyrightLabel.setBounds(pageArea.removeFromTop(AboutGuiValue::PluginCioyright::areaHeight));

    manualLinkButton.setBounds(pageArea.removeFromTop(AboutGuiValue::ManualLink::areaHeight));

    // VST Logo Row
    auto vstLogoArea = pageArea.removeFromTop(AboutGuiValue::VstLogo::areaHeight);
    vst3Logo.setBounds(vstLogoArea.withSizeKeepingCentre(AboutGuiValue::VstLogo::width, AboutGuiValue::VstLogo::height));

    // VST Guideline Text
    vstGuidelineLabel.setBounds(pageArea.removeFromTop(AboutGuiValue::VstNotice::areaHeight));

    auto gplNoticeArea = pageArea.removeFromTop(AboutGuiValue::GplNotice::areaHeight);

    gplNoticeLabel.setBounds(gplNoticeArea);

    auto gplLinkArea = pageArea.removeFromTop(AboutGuiValue::GplLink::areaHeight);

    gplLinkButton.setBounds(gplLinkArea);
}

void GuiAbout::paint(juce::Graphics& g)
{
    // 描画領域を取得
    auto area = getLocalBounds().toFloat();

    // FXペインまでは描画しない
    auto bgArea = area.removeFromLeft(area.getWidth() - (float)EditorGuiValue::Fx::width);

    // 半透明の黒色を設定 (0.6f の部分で透明度を 0.0〜1.0 の間で調整できます)
    g.setColour(GuiColor::AboutTab::Board);

    // 角丸の矩形で塗りつぶす (角を少し丸くするとUIになじみやすいです)
    g.fillRoundedRectangle(bgArea, 8.0f);

    // ※ 角丸が不要で真四角にしたい場合は以下を使用します
    // g.fillRect(area);
}
