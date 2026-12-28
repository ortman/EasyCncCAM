#ifndef _OPERATION_DRILL_HPP_
#define _OPERATION_DRILL_HPP_

#include "Operation.hpp"

class OperationDrill : public Operation {
protected:
	Vector<Pointf> drills;
	Pointf center = {0., 0.};
	OperationDrill(){};

	struct Pocket {
		double wallRadius;
		double entryRadius;
		double layerDepth;
		double radialStep;
		double maxPitch;
	};

	Pocket pocketGeometry() const {
		const double d = tool.diameter;
		const double wallRadius = (diameter - d) / 2.;
		const double entryRadius = min(wallRadius, d / 4.);
		const double layerDepth = d * 0.1;
		const double maxPitch = min(layerDepth, M_2PI * entryRadius * tan(M_PI / 180.));
		return {wallRadius, entryRadius, layerDepth, d * 0.2, maxPitch};
	}

	void millPocket(String& s, GCode& g, Pointf p, const Pocket& pocket) const {
		const double entry = pocket.entryRadius;
		s << g.Move1(p.x + entry, p.y, NAN, tool.feedRateXY);
		s << g.MoveZ1(0., tool.feedRateZ);

		const int layers = max(1, (int)ceil(depth / pocket.layerDepth - 1e-10));
		const int rings = (int)ceil((pocket.wallRadius - entry) / pocket.radialStep - 1e-10);
		double startDepth = 0.;
		for (int layer = 1; layer <= layers; ++layer) {
			const double endDepth = layer == layers ? depth : layer * pocket.layerDepth;
			const double drop = endDepth - startDepth;
			const int turns = max(1, (int)ceil(drop / pocket.maxPitch - 1e-10));
			const int halves = 2 * turns;
			// Evenly distribute the drop so each layer ends on the positive X side.
			for (int half = 1; half <= halves; ++half) {
				double offset = half % 2 ? -entry : entry;
				double z = half == halves ? -endDepth : -(startDepth + drop * half / halves);
				s << g.Move3(p.x + offset, p.y, offset, 0., z, tool.feedRateXY);
			}

			// Finish the floor at constant Z, including the entry circle.
			for (int ring = 0; ring <= rings; ++ring) {
				double r = ring == rings ? pocket.wallRadius : entry + ring * pocket.radialStep;
				if (ring > 0) s << g.Move1(p.x + r, p.y);
				s << g.Move3(p.x - r, p.y, -r, 0.);
				s << g.Move3(p.x + r, p.y, r, 0.);
			}
			if (layer == layers) s << g.Move1(p.x, p.y);
			else if (rings > 0) s << g.Move1(p.x + entry, p.y);
			startDepth = endDepth;
		}
	}

	void millThread(String& s, GCode& g, Pointf p) const {
		const double radius = (diameter - tool.diameter) / 2.;
		const double halfStep = tool.threadStep / 2.;
		const double travel = depth + 0.5;
		s << g.Move1(p.x + radius, p.y, NAN, tool.feedRateXY);

		// Each clockwise semicircle starts on alternating sides of the bore.
		for (int i = 0; ; ++i) {
			double startX = i % 2 == 0 ? radius : -radius;
			double remaining = travel - i * halfStep;
			if (remaining <= halfStep + 1e-9) {
				double angle = M_PI * min(remaining / halfStep, 1.);
				s << g.Move2(p.x + startX * cos(angle), p.y - startX * sin(angle),
				             -startX, 0., -depth);
				break;
			}
			s << g.Move2(p.x - startX, p.y, -startX, 0., 0.5 - (i + 1) * halfStep);
		}
		s << g.Move1(p.x, p.y);
	}
	
public:
	virtual void Draw(DrawPainter &p, Rectf& viewRect, double scale, bool isMeasurers = false, bool isCurrent = false) {
		if (diameter <= 0.) return;
		const double holeRadius = diameter / 2.;
		if (tool.type == Tool::Thread) {
			for (const Pointf& pd : drills) {
				p.Move(
					pd.x,
					pd.y + holeRadius
				);
				p.Arc(pd, holeRadius, M_PI_2, M_PI_2 * 3.);
			}
			p.Stroke(Settings::threadLineWidth / scale, isCurrent ? Green : Settings::threadColor);
		} else {
			for (const Pointf& pd : drills) {
				p.Circle(pd.x, pd.y, holeRadius);
			}
			p.Stroke(Settings::drillLineWidth / scale, isCurrent ? Green : Settings::drillColor);
		}
		if (isMeasurers && drills.GetCount() > 0) {
			const Pointf &d = drills[0];
			DrawMeasureDiameter(p, scale, d.x, d.y, diameter,
					(String(tool.type == Tool::Thread ? "M" : "Ø") + MesureValString(diameter)),
					tool.type == Tool::Thread ? -30. : 45.);
			if (center.x != 0.) {
				if (center.x > 0.)
					DrawMeasureLine(p, scale, 0., 0., center.x, 0., MesureValString(abs(center.x)), Settings::measurersArrowSize / scale);
				else
					DrawMeasureLine(p, scale, center.x, 0., 0., 0., MesureValString(abs(center.x)), Settings::measurersArrowSize / scale);
				if (center.y != 0.) {
					p.Move(center.x, 0.); p.Line(center.x, center.y);
					p.Stroke(Settings::measurersLineWidth / scale, Settings::measurersColor);
				}
			}
			if (center.y != 0.) {
				if (center.y > 0.)
					DrawMeasureLine(p, scale, 0., center.y, 0., 0.,MesureValString(abs(center.y)), Settings::measurersArrowSize / scale);
				else
					DrawMeasureLine(p, scale, 0., 0., 0., center.y, MesureValString(abs(center.y)), Settings::measurersArrowSize / scale);
				if (center.x != 0.) {
					p.Move(0., center.y); p.Line(center.x, center.y);
					p.Stroke(Settings::measurersLineWidth / scale, Settings::measurersColor);
				}
			}
		}
	}
	
	OperationDrill(Operation* operation) {
		tool = operation->getTool();
		diameter = operation->getDiameter();
		depth = operation->getDepth();
		OperationDrill *dr = dynamic_cast<OperationDrill*>(operation);
		if (dr) {
			center = dr->center;
		}
	}

	~OperationDrill(){};
	
	Pointf getCenter() {return center;}
	void setCenter(const Pointf p) {
		center = p;
		calculate();
	}
	
	Vector<Pointf>& getDrills() {return drills;}
		
	virtual String ToString() {
		const char* name = tool.type == Tool::Thread ? t_("Threading") :
		                   tool.type == Tool::Mill ? t_("Milling") : t_("Drilling");
		return String(name) +
				" (" + MesureValString(diameter) + "x" + MesureValString(depth) + ")";
	}
	
	String validate() {
		if (!tool.isValid()) return Format(t_("Tool (%s) is not valid parameters!"), tool.ToString());
		const double resolution = tool.type == Tool::Drill ? 0.001 : 0.000001;
		if (!IsFin(depth) || depth < resolution || depth > tool.length)
			return t_("Depth must be positive and within the tool length.");
		if (tool.type == Tool::Thread && diameter - tool.diameter < 2 * resolution)
			return t_("Thread diameter must be greater than the cutter diameter.");
		if (tool.type == Tool::Thread && (tool.threadStep < 2 * resolution ||
		    (depth + 0.5) / tool.threadStep > 1000000.))
			return t_("Thread radius or pitch is too small for this program.");
		if (drills.IsEmpty()) return t_("No holes to machine.");
		if (tool.type == Tool::Mill) {
			if (!IsFin(diameter) || diameter <= tool.diameter)
				return t_("Hole diameter must be greater than the cutter diameter.");
			const Pocket pocket = pocketGeometry();
			if (pocket.maxPitch < 2 * resolution)
				return t_("The milling entry radius is too small.");
			const double layers = ceil(depth / pocket.layerDepth);
			const double rings = ceil((pocket.wallRadius - pocket.entryRadius) / pocket.radialStep);
			const double turns = ceil(min(depth, pocket.layerDepth) / pocket.maxPitch);
			if (layers * (turns + rings + 1) * drills.GetCount() > 1000000.)
				return t_("Too many milling passes.");
		}
		for (Pointf p : drills) {
			if (!IsFin(p.x) || !IsFin(p.y)) return t_("Invalid hole coordinates.");
		}
		return "";
	}

	virtual const String gcode(GCode &g) {
		String s;
		calculate();
		if (!validate().IsEmpty()) return "";
		s << g.SetTool(tool);
		s << g.RunSpindele(tool.speed);
		s << g.CoolantOn();
		s << g.MoveZ0(-safeToolH);
		const Pocket pocket = tool.type == Tool::Mill ? pocketGeometry() : Pocket{};
		for (Pointf p : drills) {
			s << g.Move0(p.x, p.y);
			s << g.MoveZ0(0.5);
			if (tool.type == Tool::Thread) {
				millThread(s, g, p);
			} else if (tool.type == Tool::Mill) {
				millPocket(s, g, p, pocket);
			} else {
				for (double l = tool.diameter; l < depth; l += tool.diameter) {
					s << g.MoveZ1(-l, tool.feedRateZ);
					s << g.MoveZ0(1.);
					s << g.MoveZ0(-l + 0.5);
				}
				s << g.MoveZ1(-depth, tool.feedRateZ);
			}
			s << g.MoveZ0(-safeToolH);
		}
		s << g.CoolantOff();
		return s;
	}
};

#endif