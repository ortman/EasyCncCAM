#ifndef _OPERATION_DRILL_ROUNDLESS_HPP_
#define _OPERATION_DRILL_ROUNDLESS_HPP_

#include "OperationDrill.hpp"

enum ODR_RD {
	ODR_Radius = 1,
	ODR_Diameter = 2
};

class OperationDrillRoundless : public OperationDrill {
private:
	double diameterArray = 30.;
	int count = 6;
	double startAngle = 0.;
	double sector = 360.;
	
	void calculate() override {
		drills.clear();
		double shiftAngle;
		if (sector < 360. && count > 1) {
			shiftAngle = M_2PI * sector / 360. / (count - 1);
		} else {
			shiftAngle = M_2PI / count;
		}
		for (int i=0; i<count; ++i) {
			drills.Add({
				center.x + diameterArray / 2. * cos(startAngle * M_PI / 180. + shiftAngle * i),
				center.y + diameterArray / 2. * sin(startAngle * M_PI / 180. + shiftAngle * i)
			});
		}
	}
	
public:
	OperationDrillRoundless() {
		calculate();
	}
	
	OperationDrillRoundless(Operation *operation) : OperationDrill(operation) {
		calculate();
	}
	
	OperationDrillRoundless(Pointf center, double diameterArray, int count, double startAngle, double sector) {
		setRoundless(center, diameterArray, count, startAngle, sector);
	}
	
	double getDiameterArray() {
		return diameterArray;
	}
	
	void setDiameterArray(const double d) {
		diameterArray = d;
		calculate();
	}
	
	int getCount() {
		return count;
	}
	
	void setCount(const int c) {
		count = c;
		calculate();
	}
	
	double getStartAngle() {
		return startAngle;
	}
	
	void setStartAngle(const double a) {
		startAngle = a;
		calculate();
	}
	
	double getSector() {
		return sector;
	}
	
	void setSector(const double s) {
		sector = s;
		calculate();
	}
	
	void setRoundless(Pointf center, double diameterArray, int count, double startAngle, double sector) {
		if (diameterArray <= 0. || count <= 0) return;
		this->center = center;
		this->diameterArray = diameterArray;
		this->count = count;
		this->startAngle = startAngle;
		this->sector = sector;
		calculate();
	}
	
	Rectf getRect() override {
		double width2 = (diameterArray + tool.diameter) / 2.;
		double height2 = width2;
		return {
			-width2 + center.x,
			-height2 + center.y,
			width2 + center.x,
			height2 + center.y
		};
	}
	
	virtual String ToString() override {
		return OperationDrill::ToString() + " " + t_("Diameter:") + " " + MesureValString(diameterArray) +
		       ", " + t_("Count:") + " " + IntStr(count);
	}
	
	virtual void Draw(DrawPainter& p, Rectf& viewRect, double scale, bool isMeasurers = false, bool isCurrent = false) override {
		OperationDrill::Draw(p, viewRect, scale, isMeasurers, isCurrent);
		if (isMeasurers) {
			if (sector > 0. && sector < 360.) {
				double radiusArc = diameterArray / 4.;
				p.Move(center);
				p.Line(
					center.x + diameterArray / 2. * cos(startAngle * M_PI / 180.),
					center.y - diameterArray / 2. * sin(-startAngle * M_PI / 180.)
				);
				p.Arc(center, diameterArray / 2., startAngle * M_PI / 180., (sector) * M_PI / 180.);
				p.Line(center);
				p.Move(
					center.x + radiusArc * cos(startAngle * M_PI / 180.),
					center.y - radiusArc * sin(-startAngle * M_PI / 180.)
				);
				p.Arc(center, radiusArc, startAngle * M_PI / 180., (sector) * M_PI / 180.);
				p.Stroke(Settings::measurersLineWidth / scale, Settings::measurersColor);
				DrawMeasureRadius(p, scale,
					center.x, center.y,
					diameterArray / 2.,
					"Ø" + MesureValString(diameterArray),
					startAngle + sector / 2.
				);
				String textAngle = MesureValString(sector) + "°";
				Size textAngleSz = GetTextSize(textAngle, Settings::measurersFont);
				DrawText(p, scale,
				         (center.x + (radiusArc + 20./scale) * cos((-sector/2. - startAngle) * M_PI/180.)) - textAngleSz.cx/2./scale,
				         (center.y - (radiusArc + 20./scale) * sin((-sector/2. - startAngle) * M_PI/180.)) + textAngleSz.cy/2./scale,
				         0., textAngle, Settings::measurersFont, Settings::measurersColor);
			} else {
				p.Circle(center.x, center.y, diameterArray / 2.);
				p.Stroke(Settings::measurersLineWidth / scale, Settings::measurersColor);
				DrawMeasureDiameter(p, scale, center.x, center.y, diameterArray, "Ø" + MesureValString(diameterArray));
			}
		}
	}

};

class OperationRoundlessTab : public WithOperationRoudless<ParentCtrl> {
private:
	OperationDrillRoundless *operation = NULL;
	
public:
	Event<> WhenPushToolEditor;
	OperationRoundlessTab() {
		CtrlLayout(*this);
		updateToolList();;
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
		eDiameterArray.WhenAction = [=] {
			double d = eDiameterArray;
			if (operation && IsFin(d) && d > 0.) {
				operation->setDiameterArray(d);
				Action();
			}
		};
		eCount.WhenAction = [=] {
			int c = eCount;
			if (operation && c > 0) {
				operation->setCount(c);
				Action();
			}
		};
		eStartAngle.WhenAction = [=] {
			double angle = eStartAngle;
			if (operation && IsFin(angle)) {
				operation->setStartAngle(angle);
				Action();
			}
		};
		eSector.WhenAction = [=] {
			double sector = eSector;
			if (operation && IsFin(sector)) {
				operation->setSector(sector);
				Action();
			}
		};
	}
	
	OperationDrillRoundless* setOperation(Operation *operation) {
		if (operation == NULL) {
			this->operation = NULL;
			dlTool = -1;
			eDepth.Clear();
			eDiameter.Clear();
			eDiameter.Disable();
			eCenterShiftX.Clear();
			eCenterShiftY.Clear();
			eDiameterArray.Clear();
			eCount.Clear();
			eStartAngle.Clear();
			eSector.Clear();
			return NULL;
		}
		OperationDrillRoundless *drRoundless = dynamic_cast<OperationDrillRoundless*>(operation);
		bool isCreateNew = (drRoundless == NULL);
		if (isCreateNew) {
			drRoundless = new OperationDrillRoundless(operation);
		}
		this->operation = drRoundless;
		dlTool <<= drRoundless->getTool();
		drRoundless->updateDiameterField(eDiameter);
		eDepth <<= drRoundless->getDepth();
		eCenterShiftX <<= drRoundless->getCenter().x;
		eCenterShiftY <<= drRoundless->getCenter().y;
		eDiameterArray <<= drRoundless->getDiameterArray();
		eCount <<= drRoundless->getCount();
		eStartAngle <<= drRoundless->getStartAngle();
		eSector <<= drRoundless->getSector();
		
		return isCreateNew ? drRoundless : NULL;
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
