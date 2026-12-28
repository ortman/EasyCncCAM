#ifndef _OPERATION_LIST_HPP_
#define _OPERATION_LIST_HPP_

#include <Core/Core.h>
#include "OperationDrillArray.hpp"
#include "OperationDrillRoundless.hpp"
#include "OperationMilling.hpp"

using namespace Upp;

class OperationList : public ColumnList {
	struct OperationListDisplay : public Display {
		virtual void Paint(Draw& w, const Rect& r, const Value& q, Color ink, Color paper, dword style) const {
			PaintBackground(w, r, q, ink, paper, style);
			Operation* op = (Operation*)(int64)q;
			if (op != NULL) {
				String s = op->ToString();
				int tcy = GetTextSize(s, StdFont()).cy;
			  //int c = r.Deflated(1).GetSize().cy;
			  int c = 0;
				w.DrawText(r.left + c + 3, r.top+(r.GetHeight() - tcy) / 2, s, StdFont(), ink);
			}
		}
	};
	
	OperationListDisplay operationListDisplay;
public:
	Event<> WhenRemove;
	Event<int, int> WhenMove;
	
	OperationList() {
		SetDisplay(operationListDisplay);
		WhenDrag = [=] {
			if (IsCursor())
				DoDragAndDrop(InternalClip(*this, "operations"), GetDragSample(), DND_MOVE);
		};
		WhenDropInsert = [=](int i, PasteClip& d) {
			if (d.GetAction() != DND_MOVE || GetInternalPtr<OperationList>(d, "operations") != this ||
			    !AcceptInternal<OperationList>(d, "operations")) return;
			int from = GetCursor();
			if (from < 0 || i == from || i == from + 1) return;
			InsertDrop(i, *this, d);
			WhenMove(from, GetCursor());
		};
	}
	
	virtual bool HotKey(dword key) {
		switch (key) {
			case K_DELETE: {
				int i = GetCursor();
				if (i >= 0) {
					if (PromptYesNo(t_("Remove the selected operation?"))) WhenRemove();
				}
				return true;
			}
		}
		return false;
	}

};



#endif
