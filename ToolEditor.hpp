#ifndef _TOOL_EDITOR_HPP_
#define _TOOL_EDITOR_HPP_

#include "Resource.h"
#include "Tool.hpp"
#include "Settings.hpp"

class ToolEditor : public WithToolEditorLayout<TopWindow> {
private:
	struct ToolListDisplay : public Display {
		virtual void Paint(Draw& w, const Rect& r, const Value& q, Color ink, Color paper, dword style) const {
			PaintBackground(w, r, q, ink, paper, style);
			Tool tool = q;
			switch (tool.type) {
				case Tool::Drill:  w.DrawImage(r, ResourceImage::Drill()); break;
				case Tool::Mill:   w.DrawImage(r, ResourceImage::Mill()); break;
				case Tool::Thread: w.DrawImage(r, ResourceImage::Thread()); break;
				default: break;
			}
			String toolTypeString = Tool::typeToString(tool.type, true);
			Font paramsFont = StdFont();
			if (tool.type == Tool::Thread) {
				toolTypeString = tool.ToString();
			} else paramsFont.Height((int)(paramsFont.GetHeight() * 1.6));
			Size toolTyleStringSize = GetTextSize(toolTypeString, StdFont());
			int txtY = r.top + 30;
			w.DrawText(r.left + (r.Width() - toolTyleStringSize.cx) / 2, txtY, toolTypeString, StdFont(), ink);
			txtY += toolTyleStringSize.cy;
			String toolParams = DblStr(tool.diameter) + " x " + DblStr(tool.length);
			if (tool.type == Tool::Thread) toolParams = String("L") << DblStr(tool.length);
			Size toolParamsSize = GetTextSize(toolParams, paramsFont);
			w.DrawText(r.left + (r.Width() - toolParamsSize.cx) / 2, txtY, toolParams, paramsFont, ink);
			//txtY += paramsFont.GetHeight();
		}
		
		virtual Size GetStdSize(const Value& q) const {
			return {100, 100};
		}
	};
	
	ToolListDisplay toolListDisplay;
	Tool selectedTool;
public:
	ToolEditor() {
		CtrlLayout(*this, t_("Tool editor"));
		Sizeable().Zoomable();
		bAdd.WhenPush = [=] {
			Tool t;
			clTools.Add(t);
			clTools.SetCursor(clTools.GetCount() - 1);
		};
		bRemove.WhenPush = [=] {
			int i = clTools.GetCursor();
			if (i >= 0) {
				clTools.Remove(i);
			}
		};
		eSearch.Disable();
		dlSearchType.Disable();
		
		dlType.Add(Tool::Drill, Tool::typeToString(Tool::Drill, true));
		dlType.Add(Tool::Mill, Tool::typeToString(Tool::Mill, true));
		dlType.Add(Tool::Thread, Tool::typeToString(Tool::Thread, true));
		
		dlSearchType.Add((int)-1, t_("Any"));
		dlSearchType.Add((int)Tool::Drill, Tool::typeToString(Tool::Drill, true));
		dlSearchType.Add((int)Tool::Mill, Tool::typeToString(Tool::Mill, true));
		dlSearchType.Add((int)Tool::Thread, Tool::typeToString(Tool::Thread, true));
		dlSearchType = 0;
		
		clTools.SetDisplay(toolListDisplay).RowMode().ItemWidth(100).ItemHeight(100);
		clTools.WhenDrag = [=] {
			if (clTools.IsCursor())
				clTools.DoDragAndDrop(InternalClip(clTools, "tool-editor"), clTools.GetDragSample(), DND_MOVE);
		};
		clTools.WhenDropInsert = [=](int i, PasteClip& d) {
			if (GetInternalPtr<ColumnList>(d, "tool-editor") == &clTools &&
			    AcceptInternal<ColumnList>(d, "tool-editor"))
				clTools.InsertDrop(i, d);
		};
		clTools.WhenSel = [=] {
			int i = clTools.GetCursor();
			if (i >= 0) {
				selectedTool = clTools.GetValue(i);
				dlType <<= selectedTool.type;
				eDiameter <<= selectedTool.diameter;
				eLength <<= selectedTool.length;
				eSpeed <<= selectedTool.speed;
				eFeedRateZ <<= selectedTool.feedRateZ;
				eFeedRateXY <<= selectedTool.feedRateXY;
				eFeedRateXY.Enable(dlType != Tool::Drill);
				eThreadStep <<= selectedTool.threadStep;
				eThreadStep.Enable(dlType == Tool::Thread);
			} else {
				dlType = -1;
				eDiameter.Clear();
				eLength.Clear();
				eSpeed.Clear();
				eFeedRateZ.Clear();
				eFeedRateXY.Clear();
				eThreadStep.Clear();
			}
		};
		dlType.WhenAction = [=] {
			int i = clTools.GetCursor();
			Tool::Type t = (Tool::Type)(int)dlType.GetData();
			if (t > 0 && i >= 0) {
				eFeedRateXY.Enable(t != Tool::Drill);
				eThreadStep.Enable(t == Tool::Thread);
				if (selectedTool.type != t) selectedTool.initialHoleDiameter = 0.;
				selectedTool.type = t;
				clTools.Set(i , selectedTool);
				clTools.Refresh();
			}
		};
		eDiameter.WhenAction = [=] {
			int i = clTools.GetCursor();
			if (i >= 0) {
				if (selectedTool.diameter != (double)eDiameter) selectedTool.initialHoleDiameter = 0.;
				selectedTool.diameter = eDiameter;
				clTools.Set(i , selectedTool);
				clTools.Refresh();
			}
		};
		eLength.WhenAction = [=] {
			int i = clTools.GetCursor();
			if (i >= 0) {
				selectedTool.length = eLength;
				clTools.Set(i , selectedTool);
				clTools.Refresh();
			}
		};
		eSpeed.WhenAction = [=] {
			int i = clTools.GetCursor();
			if (i >= 0) {
				selectedTool.speed = eSpeed;
				clTools.Set(i , selectedTool);
				clTools.Refresh();
			}
		};
		eFeedRateXY.WhenAction = [=] {
			int i = clTools.GetCursor();
			if (i >= 0) {
				selectedTool.feedRateXY = eFeedRateXY;
				clTools.Set(i , selectedTool);
				clTools.Refresh();
			}
		};
		eFeedRateZ.WhenAction = [=] {
			int i = clTools.GetCursor();
			if (i >= 0) {
				selectedTool.feedRateZ = eFeedRateZ;
				clTools.Set(i , selectedTool);
				clTools.Refresh();
			}
		};
		eThreadStep.WhenAction = [=] {
			int i = clTools.GetCursor();
			if (i >= 0) {
				if (selectedTool.threadStep != (double)eThreadStep) selectedTool.initialHoleDiameter = 0.;
				selectedTool.threadStep = eThreadStep;
				clTools.Set(i , selectedTool);
				clTools.Refresh();
			}
		};
		
		bOk.WhenPush = [=] {
			Settings::tools.Clear();
			int cnt = clTools.GetCount();
			for (int i = 0; i < cnt; ++i) {
				Settings::tools.Add(clTools.GetValue(i));
			}
			Settings::Save();
			WhenClose();
		};
		
		bCancel.WhenPush = [=] {
			Close();
		};
	}

	void Open() {
		clTools.Clear();
		for (Tool t : Settings::tools) {
			clTools.Add(t);
		}
		if (clTools.GetCount() > 0) clTools.SetCursor(0);
		return TopWindow::Open();
	}
};

#endif
