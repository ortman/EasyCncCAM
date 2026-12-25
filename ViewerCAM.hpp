#ifndef _VIEWER_CAM_HPP_
#define _VIEWER_CAM_HPP_

#include <Core/Core.h>
#include "OperationDrillArray.hpp"
#include "OperationDrillRoundless.hpp"
#include "OperationMilling.hpp"

using namespace Upp;

#define MIN_SCALE 0.2
#define MAX_SCALE 20.0

class ViewerCAM : public Ctrl {
private:
	static constexpr double viewMarginFactor = 1.2;
	Sizef coordSize = {100., 100.};
	Vector<Operation*>* operations = NULL;
	Operation* const* currentOp = NULL;
	bool isDrawCoordinates = true;
	bool isDrawDrillCenter = false;
	bool isDrawMeasure = true;
	Rectf viewRect = {-50., -50., 50., 50.};
	Point startDrag = {-1, -1};
	Point shiftDrag = {0, 0};
	
	double GetViewScale(Size sz) const {
		Sizef viewSize = viewRect.GetSize();
		return min(sz.cx / viewSize.cx, sz.cy / viewSize.cy);
	}

	void addViewMargins() {
		Size sz = GetSize();
		if (sz.cx <= 0 || sz.cy <= 0) return;

		Sizef viewSize = viewRect.GetSize();
		double scale = GetViewScale(sz);
		double cx = (sz.cx / scale * viewMarginFactor - viewSize.cx) / 2.;
		double cy = (sz.cy / scale * viewMarginFactor - viewSize.cy) / 2.;
		viewRect.Inflate(cx, cy);
	}

	void drawCoordinates(DrawPainter &p, double scale) {
		p.Move(0., 0.); p.Line(coordSize.cx / scale, 0., true);
		p.Stroke(Settings::measurersLineWidth / scale, Red());
		p.Move(0., 0.); p.Line(0., coordSize.cy / scale, true);
		p.Stroke(Settings::measurersLineWidth / scale, Green());
	}
	
public:
	bool GetDrawCoordinates() { return isDrawCoordinates; }
	void SetDrawCoordinates(bool isDraw = true) {
		isDrawCoordinates = isDraw;
		Refresh();
	}
	
	bool GetDrawDrillCenter() { return isDrawDrillCenter; }
	void SetDrawDrillCenter(bool isDraw = true) {
		isDrawDrillCenter = isDraw;
		Refresh();
	}
	
	bool GetDrawMeasure() { return isDrawMeasure; }
	void SetDrawMeasure(bool isDraw = true) {
		isDrawMeasure = isDraw;
		Refresh();
	}
	
	void Paint(Draw &w) {
		Size sz = GetSize();
		DrawPainter p(w, sz);
		p.Clear(Settings::viewerBG);
		double scale = GetViewScale(sz);
		Xform2D transform = Xform2D::Translation(shiftDrag.x, shiftDrag.y);
		transform = Xform2D::Translation(-viewRect.left, -viewRect.bottom) * Xform2D::Scale(scale, -scale) * transform;
		
		p.Transform(transform);
		if (operations != NULL) {
			OperationDrill *od;
			for (Operation* o : *operations) {
				if (currentOp != NULL && o == *currentOp) continue;
				if (o != NULL) {
					od = dynamic_cast<OperationDrill*>(o);
					if (od != NULL) {
						od->Draw(p, viewRect, scale, isDrawMeasure, isDrawDrillCenter, false);
					} else {
						o->Draw(p, viewRect, scale, isDrawMeasure);
					}
				}
			}
			if (currentOp != NULL && *currentOp != NULL) {
				od = dynamic_cast<OperationDrill*>(*currentOp);
				if (od != NULL) {
					od->Draw(p, viewRect, scale, isDrawMeasure, isDrawDrillCenter, true);
				} else {
					(*currentOp)->Draw(p, viewRect, scale, isDrawMeasure);
				}
			}
		}
		if (isDrawCoordinates) drawCoordinates(p, scale);
	}
	
	void setOperations(Vector<Operation*>* o, Operation* const* currentOperation) {
		operations = o;
		currentOp = currentOperation;
		Refresh();
	}
	
	void MouseWheel(Point p, int zdelta, dword keyflags) {
		double scale = GetViewScale(GetSize());
		if (scale <= 0. || zdelta == 0) return;

		double factor = (zdelta < 0) ? 1.2 : (1. / 1.2);
		Sizef viewSize = viewRect.GetSize();
		// Keep the point under the cursor fixed, including during a drag.
		double left = viewRect.left + (p.x - shiftDrag.x) * (1. - factor) / scale;
		double bottom = viewRect.bottom - (p.y - shiftDrag.y) * (1. - factor) / scale;
		viewRect = {
			left,
			bottom - viewSize.cy * factor,
			left + viewSize.cx * factor,
			bottom
		};
		Refresh();
	}
	
	virtual void LeftDown(Point p, dword keyflags) {
		startDrag = {p.x, p.y};
		Ctrl::OverrideCursor(Image::SizeAll());
	}
	
  virtual void MouseMove(Point p, dword keyflags) {
    if (startDrag.x > 0.) {
      shiftDrag.x = p.x - startDrag.x;
      shiftDrag.y = p.y - startDrag.y;
      Ctrl::Refresh();
    }
  }
    
	virtual void LeftUp(Point p, dword keyflags) {
		double scale = GetViewScale(GetSize());
		double shiftX = shiftDrag.x / scale;
		double shiftY = shiftDrag.y / scale;
		viewRect = {
			viewRect.left - shiftX,
			viewRect.top + shiftY,
			viewRect.right - shiftX,
			viewRect.bottom + shiftY
		};
		startDrag = {-1,  -1};
		shiftDrag = {0, 0};
		Refresh();
		Ctrl::OverrideCursor(Image::Arrow());
	}
	
	void updateOperationView() {
		if (Settings::viewerAutoRescale && currentOp != NULL && *currentOp != NULL) {
			Rectf operationRect = (*currentOp)->getRect();
			// Expand the area inside the margins before restoring the padding.
			double inset = (1. - 1. / viewMarginFactor) / 2.;
			Sizef viewSize = viewRect.GetSize();
			Rectf innerRect = viewRect.Deflated(viewSize.cx * inset, viewSize.cy * inset);
			if (!innerRect.Contains(operationRect)) {
				innerRect.Union(operationRect);
				viewRect = innerRect;
				addViewMargins();
			}
		}
		Refresh();
	}

	void showOperationView(Operation& operation) {
		viewRect = operation.getRect();
		if (viewRect.GetWidth() == 0. && viewRect.GetHeight() == 0.) {
			viewRect.Inflate(0.5);
		}
		addViewMargins();
		Refresh();
	}

	void showAllView() {
		if (operations != NULL && operations->GetCount() > 0) {
			int cnt = operations->GetCount();
			Operation *o;
			viewRect = {0., 0., 0., 0.};
			for (int i = 0; i < cnt; ++i) {
				o = (*operations)[i];
				if (o != NULL) {
					viewRect.Union(o->getRect());
				}
			}
		} else {
			viewRect = {-100., -100., 100., 100.};
		}
		addViewMargins();
		Refresh();
	}
};

#endif
