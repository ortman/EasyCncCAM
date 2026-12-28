#ifndef _SETTINGS_WINDOW_HPP_
#define _SETTINGS_WINDOW_HPP_

#include "ToolEditor.hpp"

class SettingsWindow : public WithSettingsLayout<TopWindow> {
private:
	void updateFields() {
		eFileExt <<= Settings::fileExt;
		dlFileNameStyle <<= (int)Settings::fileNameStyle;
		cViewerBG <<= Settings::viewerBG;
		cDrillColor <<= Settings::drillColor;
		eThreadLineWidth <<= Settings::threadLineWidth;
		cThreadColor <<= Settings::threadColor;
		eDrillLineWidth <<= Settings::drillLineWidth;
		cMeasurersColor <<= Settings::measurersColor;
		eMeasurersFont <<= Settings::measurersFont.GetHeight();
		eMeasurersLineWidth <<= Settings::measurersLineWidth;
		eMeasurersArrowSize <<= Settings::measurersArrowSize;
		eMeasurersArrowAngle <<= Settings::measurersArrowAngle * 360. / M_PI;
	}
public:
	ToolEditor toolEditor;
	
	SettingsWindow() {
		CtrlLayout(*this, t_("Settings"));
		Sizeable().Zoomable();
		dlFileNameStyle.Add(Settings::Detailed, t_("Detailed"));
		dlFileNameStyle.Add(Settings::Compact, t_("Compact"));
		dlFileNameStyle.Add(Settings::Short83, "8.3");
		
		bToolEditor.WhenPush = [=] {
			if (toolEditor.IsOpen()) {
				toolEditor.SetFocus();
			} else {
				toolEditor.Open();
			}
		};
		bDefault.WhenPush = [=] {
			Settings::RestoreDefault();
			updateFields();
			WhenAction();
		};
		bSave.WhenPush = [=] {
			if (!Settings::isValidFileExt()) {
				ErrorOK(t_("For 8.3, enter 1 to 3 Latin letters or digits for the extension."));
				return;
			}
			Settings::Save();
			WhenClose();
		};
		bCancel.WhenPush = [=] {
			WhenClose();
		};
		dlFileNameStyle.WhenAction = [=] {
			Settings::fileNameStyle = (Settings::FileNameStyle)(int)~dlFileNameStyle;
			WhenAction();
		};
		eFileExt.WhenAction = [=] {
			Settings::fileExt = ~eFileExt;
			WhenAction();
		};
		cViewerBG.WhenAction = [=] {
			Settings::viewerBG = ~cViewerBG;
			WhenAction();
		};
		cDrillColor.WhenAction = [=] {
			Settings::drillColor = ~cDrillColor;
			WhenAction();
		};
		eDrillLineWidth.WhenAction = [=] {
			Settings::drillLineWidth = ~eDrillLineWidth;
			WhenAction();
		};
		cThreadColor.WhenAction = [=] {
			Settings::threadColor = ~cThreadColor;
			WhenAction();
		};
		eThreadLineWidth.WhenAction = [=] {
			Settings::threadLineWidth = ~eThreadLineWidth;
			WhenAction();
		};
		cMeasurersColor.WhenAction = [=] {
			Settings::measurersColor = ~cMeasurersColor;
			WhenAction();
		};
		eMeasurersFont.WhenAction = [=] {
			Settings::measurersFont.Height(~eMeasurersFont);
			WhenAction();
		};
		eMeasurersLineWidth.WhenAction = [=] {
			Settings::measurersLineWidth = ~eMeasurersLineWidth;
			WhenAction();
		};
		eMeasurersArrowSize.WhenAction = [=] {
			Settings::measurersArrowSize = ~eMeasurersArrowSize;
			WhenAction();
		};
		eMeasurersArrowAngle.WhenAction = [=] {
			Settings::measurersArrowAngle = (double)~eMeasurersArrowAngle * M_PI / 360.;
			WhenAction();
		};
	}

	void Close() {
		Settings::Load();
		TopWindow::Close();
	}
	void Open() {
		updateFields();
		TopWindow::Open();
	}
};

#endif
