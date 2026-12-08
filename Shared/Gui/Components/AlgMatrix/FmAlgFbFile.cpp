#include "./FmAlgFbFile.h"

#include "./GuiFmAlgRouting.h"

#include "Shared/Core/Const/ConstFileValues.h"
#include "Shared/Core/Editor/EditorParamBrowserText.h"
#include "Shared/Core/Gui/GuiHost.h"
#include "Shared/Core/Gui/GuiRefresh.h"
#include "Shared/Core/Io/ParamFile.h"

namespace
{
	const Io::ParamFormat algFbFormat{ "algMatrix", 1 };

	const juce::String numOpsKey = "numOps";
	const juce::String matrixKey = "algMatrix";

	juce::String feedbackKey(int op) { return "feedback" + juce::String(op + 1); }
}

namespace FmAlgFbFile
{
	void write(const juce::File& file, GuiFmAlgMatrix& matrix, const GetFeedback& feedback)
	{
		if (file == juce::File{}) return;

		Io::ParamWriter writer(algFbFormat);

		writer.set(numOpsKey, matrix.numOps);
		matrix.writeParams(writer, matrixKey);

		for (int i = 0; i < matrix.numOps; ++i) writer.set(feedbackKey(i), feedback(i));

		writer.writeTo(file);
	}

	bool read(const juce::File& file, GuiFmAlgMatrix& matrix, const SetFeedback& setFeedback)
	{
		if (!file.existsAsFile()) return false;

		auto reader = Io::ParamReader::open(file, algFbFormat);

		if (!reader.has_value()) return false;

		const int fileOps = juce::jlimit(0, FmAlgState::maxOps, reader->getInt(numOpsKey, matrix.numOps));

		// 書かれていない OP のつながりは外す。空の行列から読み始める
		FmAlgState empty;

		empty.numOps = matrix.numOps;
		matrix.setState(empty);
		matrix.readParams(*reader, matrixKey);

		for (int i = 0; i < matrix.numOps; ++i)
		{
			if (i < fileOps) setFeedback(i, reader->getFloat(feedbackKey(i), 0.0f));
			else setFeedback(i, std::nullopt);
		}

		return true;
	}

	void importWithBrowser(const GuiContext& ctx, GuiFmAlgMatrix& matrix, const SetFeedback& setFeedback,
		std::function<void()> onLoaded)
	{
		auto* m = &matrix;
		auto& host = ctx.audioProcessor;

		ctx.editor.openParamBrowser(host.defaultAlgMatrixParamDir, { EditorGuiText::ParamBrowser::kindAlgFb },
			[m, &host, setFeedback, onLoaded](const juce::File& file) {
				if (!file.existsAsFile()) return;

				host.defaultAlgMatrixParamDir = file.getParentDirectory().getFullPathName();

				bool ok = false;

				{
					// 読み終えてからまとめて描き直す
					GuiRefresh::Batch batch;

					ok = read(file, *m, setFeedback);
				}

				if (ok && onLoaded) onLoaded();
			});
	}

	void exportWithBrowser(const GuiContext& ctx, GuiFmAlgMatrix& matrix, const GetFeedback& feedback)
	{
		auto* m = &matrix;
		auto& host = ctx.audioProcessor;

		ctx.editor.openParamBrowserToSave(host.defaultAlgMatrixParamDir, { EditorGuiText::ParamBrowser::kindAlgFb },
			Io::Extension::AlgMatrixParam,
			[m, &host, feedback](const juce::File& file) {
				if (file == juce::File{}) return;

				host.defaultAlgMatrixParamDir = file.getParentDirectory().getFullPathName();

				write(file, *m, feedback);
			});
	}
}
