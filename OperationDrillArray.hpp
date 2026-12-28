#ifndef _OPERATION_DRILL_ARRAY_HPP_
#define _OPERATION_DRILL_ARRAY_HPP_

#include "OperationDrill.hpp"

class OperationDrillArray : public OperationDrill {
public:
	typedef enum {
		LenAll = 1,
		LenBetween
	} LenType;

private:
	Sizef size;
	Size count;
	bool onCenter;
	LenType widthType;
	LenType heightType;
	
	void calculate() override {
		drills.clear();
		double sx, sy, startX, startY;
		if (count.cx > 1) {
			sx = size.cx / (count.cx - 1);
			startX = center.x - (onCenter ? size.cx / 2. : 0.);
		} else {
			sx = 0;
			startX = center.x;
		}
		if (count.cy > 1) {
			sy = size.cy / (count.cy - 1);
			startY = center.y - (onCenter ? size.cy / 2. : 0.);
		} else {
			sy = 0.;
			startY = center.y;
		}
		for (int x = 0; x < count.cx; ++x) {
			for (int y = 0; y < count.cy; ++y) {
				drills.Add({startX + x * sx, startY + y * sy});
			}
		}
	}
	
public:
	OperationDrillArray() {
		size = {20., 20.};
		count = {1, 1};
		onCenter = false;
		widthType = LenAll;
		heightType = LenAll;
		calculate();
	}
	
	OperationDrillArray(Operation *operation) : OperationDrill(operation) {
		size = {20., 20.};
		count = {1, 1};
		onCenter = false;
		widthType = LenAll;
		heightType = LenAll;
		calculate();
	}
	
	OperationDrillArray(Pointf center, Sizef size, Size count) {
		onCenter = false;
		widthType = LenAll;
		heightType = LenAll;
		setArray(center, size, count);
	}
	
	Sizef getSize() {return size;}
	void setSize(const Sizef s) {
		size = s;
		calculate();
	}
	
	Rectf getRect() override {
		double width = count.cx > 1 ? size.cx : 0.;
		double height = count.cy > 1 ? size.cy : 0.;
		double x = center.x - (onCenter ? width / 2. : 0.);
		double y = center.y - (onCenter ? height / 2. : 0.);
		return Rectf(x, y, x + width, y + height).Inflated(diameter / 2.);
	}
	
	Size getCount() {return count;}
	void setCount(const Size c) {
		count = c;
		calculate();
	}
	
	void setArray(Pointf center, Sizef size, Size count) {
		if (count.cx <= 0 || count.cy <= 0 || size.cx < 0. || size.cy < 0.) return;
		this->center = center;
		this->size = size;
		this->count = count;
		calculate();
	}
	
	bool isOnCenter() {
		return onCenter;
	}
	
	void SetOnCenter(bool c) {
		onCenter = c;
		calculate();
	}
	
	LenType getWidthType() {
		return widthType;
	}
	
	void setWidthType(LenType t) {
		widthType = t;
	}
	
	LenType getHeightType() {
		return heightType;
	}
	
	void setHeightType(LenType t) {
		heightType = t;
	}
	
	virtual String ToString() override {
		return OperationDrill::ToString() + " " + t_("Array:") + " " + count.ToString();
	}
	
	virtual void Draw(DrawPainter &p, Rectf& viewRect, double scale, bool isMeasurers = false, bool isCurrent = false) override {
		OperationDrill::Draw(p, viewRect, scale, isMeasurers, isCurrent);
		if (isMeasurers) {
			double xLeft = center.x - (onCenter ? size.cx / 2. : 0.);
			double xRight = xLeft + size.cx;
			double yBottom = center.y - (onCenter ? size.cy / 2. : 0.);
			double yTop = yBottom + size.cy;
			if (count.cx > 1) {
				if (count.cy > 1) {
					p.Move(xLeft,  yTop);
					p.Line(xRight, yTop);
					p.Line(xRight, yBottom);
					p.Line(xLeft,  yBottom);
					p.Line(xLeft,  yTop);
					p.Stroke(Settings::measurersLineWidth / scale, Settings::measurersColor);
				} else {
					yBottom = center.y;
				}
				if (tool.type != Tool::Thread) {
					DrawMeasureLine(p, scale, xLeft, yBottom, xRight, yBottom, MesureValString(size.cx), diameter / 2. + 10. / scale);
				}
			} else {
				xRight = center.x;
			}
			if (count.cy > 1 && tool.type != Tool::Thread) {
				DrawMeasureLine(p, scale, xRight, yBottom, xRight, yTop, MesureValString(size.cy), diameter / 2. + 10. / scale);
			}
		}
	}

};

class OperationArrayTab : public WithOperationArray<Ctrl> {
private:
	OperationDrillArray *operation = NULL;

	void updateSizeFields() {
		Size count = operation->getCount();
		Sizef size = operation->getSize();
		dlWidthType.Enable(count.cx > 1);
		eWidth.Enable(count.cx > 1);
		dlHeightType.Enable(count.cy > 1);
		eHeight.Enable(count.cy > 1);
		if (count.cx > 1 && operation->getWidthType() == OperationDrillArray::LenBetween)
			size.cx /= count.cx - 1;
		if (count.cy > 1 && operation->getHeightType() == OperationDrillArray::LenBetween)
			size.cy /= count.cy - 1;
		eWidth <<= size.cx;
		eHeight <<= size.cy;
	}
	
public:
	Event<> WhenPushToolEditor;
	OperationArrayTab() {
		CtrlLayout(*this);
		updateToolList();
		bToolEditor.WhenPush = [=] {
			WhenPushToolEditor();
		};
		dlTool.WhenAction = [=] {
			int i = dlTool.GetIndex();
			if (operation && i >= 0) {
				operation->setTool(dlTool.GetKey(i));
				operation->updateDiameterField(eDiameter);
				Action();
			}
		};
		eDiameter.WhenAction = [=] {
			if (operation) {
				operation->editDiameter(eDiameter);
				Action();
			}
		};
		eDepth.WhenAction = [=] {
			double d = eDepth;
			if (operation && IsFin(d) && d > 0.) {
				operation->setDepth(d);
				Action();
			}
		};
		eCenterShiftX.WhenAction = [=] {
			double x = eCenterShiftX;
			if (operation && IsFin(x)) {
				Pointf center = operation->getCenter();
				operation->setCenter({x, center.y});
				Action();
			}
		};
		eCenterShiftY.WhenAction = [=] {
			double y = eCenterShiftY;
			if (operation && IsFin(y)) {
				Pointf center = operation->getCenter();
				operation->setCenter({center.x, y});
				Action();
			}
		};
		dlWidthType.Add({
			{OperationDrillArray::LenAll, t_("Total width")},
			{OperationDrillArray::LenBetween, t_("Width between drills")}
		});
		dlWidthType.WhenAction = [=] {
			int t = dlWidthType.GetData();
			if (operation && t > 0 && operation->getCount().cx > 1) {
				operation->setWidthType((OperationDrillArray::LenType)t);
				updateSizeFields();
				Action();
			}
		};
		eWidth.WhenAction = [=] {
			double w = eWidth;
			if (operation && operation->getCount().cx > 1 && IsFin(w) && w > 0.) {
				Sizef size = operation->getSize();
				if (operation->getWidthType() == OperationDrillArray::LenAll) {
					operation->setSize({w, size.cy});
				} else {
					operation->setSize({w * (operation->getCount().cx - 1), size.cy});
				}
				Action();
			}
		};
		dlHeightType.Add({
			{OperationDrillArray::LenAll, t_("Total height")},
			{OperationDrillArray::LenBetween, t_("Height between drills")}
		});
		dlHeightType.WhenAction = [=] {
			int t = dlHeightType.GetData();
			if (operation && t > 0 && operation->getCount().cy > 1) {
				operation->setHeightType((OperationDrillArray::LenType)t);
				updateSizeFields();
				Action();
			}
		};
		eHeight.WhenAction = [=] {
			double h = eHeight;
			if (operation && operation->getCount().cy > 1 && IsFin(h) && h > 0.) {
				Sizef size = operation->getSize();
				if (operation->getHeightType() == OperationDrillArray::LenAll) {
					operation->setSize({size.cx, h});
				} else {
					operation->setSize({size.cx, h * (operation->getCount().cy - 1)});
				}
				Action();
			}
		};
		eCountX.WhenAction = [=] {
			int c = eCountX;
			if (operation && c > 0) {
				Size count = operation->getCount();
				operation->setCount({c, count.cy});
				if (operation->getWidthType() == OperationDrillArray::LenBetween) {
					Sizef s = operation->getSize();
					operation->setSize({s.cx / max(1, count.cx - 1) * max(1, c - 1), s.cy});
				}
				updateSizeFields();
				Action();
			}
		};
		eCountY.WhenAction = [=] {
			int c = eCountY;
			if (operation && c > 0) {
				Size count = operation->getCount();
				operation->setCount({count.cx, c});
				if (operation->getHeightType() == OperationDrillArray::LenBetween) {
					Sizef s = operation->getSize();
					operation->setSize({s.cx, s.cy / max(1, count.cy - 1) * max(1, c - 1)});
				}
				updateSizeFields();
				Action();
			}
		};
		oOnCenter.WhenAction = [=] {
			if (operation) {
				operation->SetOnCenter(~oOnCenter);
				Action();
			}
		};
	}
	OperationDrillArray* setOperation(Operation *operation) {
		if (operation == NULL) {
			this->operation = NULL;
			dlTool = -1;
			eDepth.Clear();
			eDiameter.Clear();
			eDiameter.Disable();
			eCenterShiftX.Clear();
			eCenterShiftY.Clear();
			eWidth.Clear();
			eHeight.Clear();
			eWidth.Disable();
			eHeight.Disable();
			dlWidthType.Disable();
			dlHeightType.Disable();
			eCountX.Clear();
			eCountY.Clear();
			oOnCenter <<= false;
			dlWidthType <<= OperationDrillArray::LenAll;
			dlHeightType <<= OperationDrillArray::LenAll;
			return NULL;
		}
		OperationDrillArray *drArray = dynamic_cast<OperationDrillArray*>(operation);
		bool isCreateNew = (drArray == NULL);
		if (isCreateNew) {
			drArray = new OperationDrillArray(operation);
		}
		this->operation = drArray;
		dlTool <<= drArray->getTool();
		drArray->updateDiameterField(eDiameter);
		eDepth <<= drArray->getDepth();
		eCenterShiftX <<= drArray->getCenter().x;
		eCenterShiftY <<= drArray->getCenter().y;
		eCountX <<= drArray->getCount().cx;
		eCountY <<= drArray->getCount().cy;
		oOnCenter <<= drArray->isOnCenter();
		dlWidthType <<= drArray->getWidthType();
		dlHeightType <<= drArray->getHeightType();
		updateSizeFields();
		
		return isCreateNew ? drArray : NULL;
	}
	void updateToolList() {
		dlTool.Clear();
		for (Tool &t : Settings::tools) {
			dlTool.Add(t, t.ToString());
		}
		if (operation != NULL) dlTool <<= operation->getTool();
	}
};

#endif
