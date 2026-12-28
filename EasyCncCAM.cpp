#include "EasyCncCAM.h"
#include "GCodeGenerator.hpp"

EasyCncCAM::EasyCncCAM() {
	CtrlLayout(*this, "Easy CNC CAM");
	Icon(ResourceImage::Mill2());
	LargeIcon(ResourceImage::Mill2());
	Sizeable().Zoomable();
	
	bShowCoordinates.SetImage(ResourceImage::Coordinates());
	bShowAll.SetImage(ResourceImage::ShowAll());
	bShowMeasure.SetImage(ResourceImage::Measure());
	
	bGenerate.SetStyle(Button::StyleOk());
	bShowCoordinates.WhenPush = [=] {
			bool enabled = !viewer.GetDrawCoordinates();
			viewer.SetDrawCoordinates(enabled);
			bShowCoordinates.SetStyle(enabled ? Button::StyleOk() : Button::StyleNormal());
	};
	bShowMeasure.WhenPush = [=] {
			bool enabled = !viewer.GetDrawMeasure();
			viewer.SetDrawMeasure(enabled);
			bShowMeasure.SetStyle(enabled ? Button::StyleOk() : Button::StyleNormal());
	};
	
	AddFrame(menu);
	menu.Set([=](Bar &bar) {
		bar.Sub(t_("File"), [=](Bar &bar) {
			bar.Add(t_("Generate CAM"), [=] {
				bGenerate.WhenPush();
			});
			bar.Add(t_("Tool editor"), [=] {
				if (settingsWindow.toolEditor.IsOpen()) {
					settingsWindow.toolEditor.SetFocus();
				} else {
					settingsWindow.toolEditor.Open();
				}
			});
		});
		bar.Sub(t_("View"), [=](Bar &bar) {
			bar.Add(t_("Show coordinate axis"), [=] {
				bool enabled = !viewer.GetDrawCoordinates();
				viewer.SetDrawCoordinates(enabled);
				bShowCoordinates.SetStyle(enabled ? Button::StyleOk() : Button::StyleNormal());
			}).Check(viewer.GetDrawCoordinates());
			bar.Add(t_("Show measurers"), [=] {
				bool enabled = !viewer.GetDrawMeasure();
				viewer.SetDrawMeasure(enabled);
				bShowMeasure.SetStyle(enabled ? Button::StyleOk() : Button::StyleNormal());
			}).Check(viewer.GetDrawMeasure());
		});
		bar.Add(t_("Settings"), [=] {
			if (settingsWindow.IsOpen()) {
				settingsWindow.SetFocus();
			} else {
				settingsWindow.Open();
			}
		});
	});
	
	bShowAll.WhenAction = [=] {
		viewer.showAllView();
	};
	
	operationSettings.Add(arrayPanel.SizePos());
	operationSettings.Add(roundlessPanel.SizePos());
	bAddArray.WhenPush = [=] { addOperation(new OperationDrillArray()); };
	bAddRoundless.WhenPush = [=] { addOperation(new OperationDrillRoundless()); };

	clOperations.WhenSel = [=] {
		int i = clOperations.GetCursor();
		currentOperation = i >= 0 ? (Operation*)(int64)clOperations.GetValue(i) : nullptr;
		updateOperationPanel();
	};

	clOperations.WhenMove = [=](int from, int to) {
		Operation* moved = operations[from];
		operations.Remove(from);
		operations.Insert(to, moved);
	};
	
	clOperations.WhenLeftDouble = [=] {
		int i = clOperations.GetItem(clOperations.GetMouseViewPos());
		if (i >= 0 && i < operations.GetCount() && operations[i] != NULL) {
			viewer.showOperationView(*operations[i]);
		}
	};

	clOperations.WhenRemove = [=] {
		int i = clOperations.GetCursor();
		if (i < 0) return;
		Operation* removed = operations[i];
		operations.Remove(i);
		clOperations.Remove(i);
		if (!clOperations.IsCursor() && !operations.IsEmpty())
			clOperations.SetCursor(operations.GetCount() - 1);
		delete removed;
	};
	bRemoveOperation.WhenPush = [=] { clOperations.WhenRemove(); };

	arrayPanel.WhenAction = roundlessPanel.WhenAction = [=] {
		viewer.updateOperationView();
		clOperations.Refresh();
	};

	arrayPanel.WhenPushToolEditor = roundlessPanel.WhenPushToolEditor = [=] {
		if (settingsWindow.toolEditor.IsOpen()) {
			settingsWindow.toolEditor.SetFocus();
		} else {
			settingsWindow.toolEditor.Open();
		}
	};
	settingsWindow.toolEditor.WhenClose = [=] {
		arrayPanel.updateToolList();
		roundlessPanel.updateToolList();
		settingsWindow.toolEditor.Close();
	};
	settingsWindow.WhenClose = [=] {
		settingsWindow.Close();
		viewer.Refresh();
	};
	settingsWindow.WhenAction = [=] {
		viewer.Refresh();
	};
	
	viewer.setOperations(&operations, &currentOperation);
	updateOperationPanel();
	
	bGenerate.WhenPush = [=] {
		if (!Settings::isValidFileExt()) {
			ErrorOK(t_("For 8.3, enter 1 to 3 Latin letters or digits for the extension."));
			return;
		}
		String ext = Settings::exportExtension();
		sel.ClearTypes().Type("GCode (*." + ext + ")", "*." + ext).AllFilesType().ActiveType(0);
		String dir = GCodeGenerator::GetSaveDirectory();
		if (!dir.IsEmpty()) sel.ActiveDir(dir);
		
		VectorMap<Tool::GroupKey, Vector<Operation*>> grOperations;
		String error = GCodeGenerator::GroupOperations(operations, grOperations);
		if (!error.IsEmpty()) {
			ErrorOK(error);
			return;
		}
		Index<String> usedNames;
		for (const Vector<Operation*>& toolOperations : grOperations.GetValues()) {
			String out = GCodeGenerator::Generate<GCodeMach3>(toolOperations);
			if (out.IsEmpty()) {
				ErrorOK(t_("Failed to generate G-code."));
				return;
			}
			String name = GCodeGenerator::GenerateFileName(toolOperations, usedNames);
			sel.Set(name);
			while (sel.ExecuteSaveAs() && !sel.Get().IsEmpty()) {
				if (Settings::fileNameStyle == Settings::Short83 &&
				    (!Settings::isFileNamePart(GetFileTitle(sel.Get()), 8) ||
				     !Settings::isFileNamePart(GetFileExt(sel.Get()).Mid(1), 3))) {
					ErrorOK(t_("Use up to 8 Latin letters or digits for the name and up to 3 for the extension."));
					sel.Set(name);
					continue;
				}
				FileOut f;
				if (f.Open(~sel)) {
					f.Put(out);
					f.Close();
					usedNames.Add(ToUpper(GetFileName(sel.Get())));
				} else {
					ErrorOK("Can not save file!");
				}
				break;
			}
		}
	};
	bShowCoordinates.SetStyle(viewer.GetDrawCoordinates() ? Button::StyleOk() : Button::StyleNormal());
	bShowMeasure.SetStyle(viewer.GetDrawMeasure() ? Button::StyleOk() : Button::StyleNormal());
	
	viewer.showAllView();
}

EasyCncCAM::~EasyCncCAM() {
	viewer.setOperations(NULL, NULL);
	arrayPanel.setOperation(nullptr);
	roundlessPanel.setOperation(nullptr);
	currentOperation = NULL;
	int cnt = operations.GetCount();
	for (int i=cnt-1; i>=0; --i) {
		if (operations[i] != NULL) delete operations[i];
	}
}

void EasyCncCAM::addOperation(OperationDrill* operation) {
	if (currentOperation) {
		operation->setTool(currentOperation->getTool());
		operation->setDepth(currentOperation->getDepth());
		operation->setDiameter(currentOperation->getDiameter());
	} else if (!Settings::tools.IsEmpty()) {
		operation->setTool(Settings::tools[0]);
	}
	operations.Add(operation);
	clOperations.Add((int64)operation);
	clOperations.SetCursor(clOperations.GetCount() - 1);
}

void EasyCncCAM::updateOperationPanel() {
	auto* array = dynamic_cast<OperationDrillArray*>(currentOperation);
	auto* roundless = dynamic_cast<OperationDrillRoundless*>(currentOperation);
	arrayPanel.setOperation(array);
	roundlessPanel.setOperation(roundless);
	arrayPanel.Show(array != nullptr);
	roundlessPanel.Show(roundless != nullptr);
	operationSettings.Show(currentOperation != nullptr);
	bRemoveOperation.Enable(currentOperation != nullptr);
	bGenerate.Enable(operations.GetCount() > 0);
	viewer.updateOperationView();
}

GUI_APP_MAIN {
	StdLogSetup(LOG_COUT|LOG_FILE);
	Settings::Load();
	int lang = GetSystemLNG();
	lang = SetLNGCharset(lang, CHARSET_UTF8);
	SetLanguage(lang);
	EasyCncCAM().Run();
}
