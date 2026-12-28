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
		if (onCenter) {
			double width2 = (size.cx + tool.diameter) / 2.;
			double height2 = (size.cy + tool.diameter) / 2.;
			return {
				-width2 + center.x,
				-height2 + center.y,
				width2 + center.x,
				height2 + center.y
			};
		} else {
			double toolRadius = tool.diameter / 2.;
			return {
				center.x - toolRadius,
				center.y - toolRadius,
				center.x + toolRadius + size.cx,
				center.y + toolRadius + size.cy
			};
		}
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
		return String(tool.type == Tool::Thread ? t_("Threading") : t_("Drilling")) +
		       "(" + MesureValString(tool.diameter) + " x " + MesureValString(depth) + ") " + t_("Array:") + " " + count.ToString();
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
					DrawMeasureLine(p, scale, xLeft, yBottom, xRight, yBottom, MesureValString(size.cx), tool.diameter / 2. + 10. / scale);
				}
			} else {
				xRight = center.x;
			}
			if (count.cy > 1 && tool.type != Tool::Thread) {
				DrawMeasureLine(p, scale, xRight, yBottom, xRight, yTop, MesureValString(size.cy), tool.diameter / 2. + 10. / scale);
			}
		}
	}

};

class OperationArrayTab : public WithOperationArray<Ctrl> {
private:
	OperationDrillArray *operation = NULL;
	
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
			if (operation && t > 0) {
				OperationDrillArray::LenType type = (OperationDrillArray::LenType)t;
				OperationDrillArray::LenType currType = operation->getWidthType();
				if (type != currType) {
					operation->setWidthType(type);
					Sizef size = operation->getSize();
					if (type == OperationDrillArray::LenAll) {
						operation->setSize({size.cx / (operation->getCount().cx - 1), size.cy});
					} else {
						operation->setSize({size.cx * (operation->getCount().cx - 1), size.cy});
					}
				}
			}
			Action();
		};
		eWidth.WhenAction = [=] {
			double w = eWidth;
			if (operation && IsFin(w) && w > 0.) {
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
			if (operation && t > 0) {
				OperationDrillArray::LenType type = (OperationDrillArray::LenType)t;
				OperationDrillArray::LenType currType = operation->getHeightType();
				if (type != currType) {
					operation->setHeightType(type);
					Sizef size = operation->getSize();
					if (type == OperationDrillArray::LenAll) {
						operation->setSize({size.cx, size.cy / (operation->getCount().cy - 1)});
					} else {
						operation->setSize({size.cx, size.cy * (operation->getCount().cy - 1)});
					}
				}
			}
			Action();
		};
		eHeight.WhenAction = [=] {
			double h = eHeight;
			if (operation && IsFin(h) && h > 0.) {
				Sizef size = operation->getSize();
				if (operation->getWidthType() == OperationDrillArray::LenAll) {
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
				if (operation->getWidthType() == OperationDrillArray::LenBetween && count.cx > 1 && c > 1) {
					Sizef s = operation->getSize();
					operation->setSize({s.cx / (count.cx - 1) * (c - 1), s.cy});
				}
				Action();
			}
		};
		eCountY.WhenAction = [=] {
			int c = eCountY;
			if (operation && c > 0) {
				Size count = operation->getCount();
				operation->setCount({count.cx, c});
				if (operation->getHeightType() == OperationDrillArray::LenBetween && count.cy > 1 && c > 1) {
					Sizef s = operation->getSize();
					operation->setSize({s.cx, s.cy / (count.cy - 1) * (c - 1)});
				}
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
			eCenterShiftX.Clear();
			eCenterShiftY.Clear();
			eWidth.Clear();
			eHeight.Clear();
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
		eDepth <<= drArray->getDepth();
		eCenterShiftX <<= drArray->getCenter().x;
		eCenterShiftY <<= drArray->getCenter().y;
		eWidth <<= drArray->getSize().cx;
		eHeight <<= drArray->getSize().cy;
		eCountX <<= drArray->getCount().cx;
		eCountY <<= drArray->getCount().cy;
		oOnCenter <<= drArray->isOnCenter();
		dlWidthType <<= drArray->getWidthType();
		dlHeightType <<= drArray->getHeightType();
		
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
