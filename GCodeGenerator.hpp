#ifndef _GCODE_GENERATOR_HPP_
#define _GCODE_GENERATOR_HPP_

#include <Core/Core.h>
#include "GCodeMach3.hpp"

using namespace Upp;

class GCodeGenerator {
	static String compactNumber(double value) {
		String number = FormatDouble(value, 6, FD_FIX);
		number.Replace(".", "P");
		return number;
	}

public:
	static String GroupOperations(const Vector<Operation*>& operations,
	                              VectorMap<Tool::GroupKey, Vector<Operation*>>& groups) {
		groups.Clear();
		for (int i = 0; i < operations.GetCount(); ++i) {
			Operation* op = operations[i];
			OperationDrill* drill = dynamic_cast<OperationDrill*>(op);
			String error = drill ? drill->validate() : String(t_("Unsupported operation."));
			if (!error.IsEmpty()) return Format("%d. %s", i + 1, error);

			groups.GetAdd(op->getTool().groupingKey()).Add(op);
		}
		return "";
	}

	template <class T>
	static String Generate(const Vector<Operation*> &operations) {
		if (operations.IsEmpty()) return "";
		String s;
		T g;
		s << g.Start();
		s << g.Label(1, "Program name");
		s << g.CoordinateSystem(1);
		s << g.AbsolutePos();
		s << g.IncrementalArcCenters();
		s << g.SetFlat(GCode::XY);
		s << g.ToolCompensationOff();
		s << g.CiclesOff();
		s << g.ToolLenCorrectionOff();
		s << g.Metric();
		s << g.FeedPerMinute();
			
		if (!operations[0]) return "";
		const Tool::GroupKey key = operations[0]->getTool().groupingKey();
		for (Operation *op : operations) {
			if (!op || op->getTool().groupingKey() != key) return "";
			String path = op->gcode(g);
			if (path.IsEmpty()) return "";
			s << g.Comment(op->ToString());
			if (op->getTool().type == Tool::Thread) {
				const Tool& t = op->getTool();
				s << g.Comment(String("M") << DblStr(op->getDiameter()) << "x" << DblStr(t.threadStep)
				               << " D" << DblStr(t.diameter));
			}
			s << path;
		}

		s << g.CoolantOff();
		s << g.SpindeleOff();
		s << g.End();

		return s;
	}

	static String GenerateFileName(const Vector<Operation*>& operations,
	                               const Index<String>& usedNames = Index<String>()) {
		if (operations.IsEmpty() || !Settings::isValidFileExt()) return "";
		const Tool& tool = operations[0]->getTool();
		double depth = 0.;
		int count = 0;
		for (Operation* o : operations) {
			depth = max(depth, o->getDepth());
			OperationDrill* dr = dynamic_cast<OperationDrill*>(o);
			if (dr) count += dr->getDrills().GetCount();
		}
		String base;
		String diameter = String(tool.type == Tool::Thread ? "T" : "D") + compactNumber(tool.diameter);
		if (Settings::fileNameStyle == Settings::Detailed) {
			base = Format(String(tool.type == Tool::Thread ? "T" : "D") + "%0.4g`x%0.5g", tool.diameter, depth);
			if (count) base << "(" << count << ")";
		} else {
			base = diameter + "X" + compactNumber(depth);
			if (count && Settings::fileNameStyle == Settings::Compact) base << "N" << count;
		}

		const String ext = "." + Settings::exportExtension();
		const bool short83 = Settings::fileNameStyle == Settings::Short83;
		if ((!short83 || base.GetCount() <= 8) && usedNames.Find(ToUpper(base + ext)) < 0)
			return base + ext;

		// Prefer a readable diameter, even if the full name is too long or already used.
		for (int n = 1; ; ++n) {
			String name = base + "V" + IntStr(n);
			if (short83) {
				name = diameter + (diameter.GetCount() <= 5 ? Format("N%02d", n) : Format("N%d", n));
				if (name.GetCount() > 8) name = Format("D%07d", n);
			}
			if (usedNames.Find(ToUpper(name + ext)) < 0) return name + ext;
		}
	}

	static String GetSaveDirectory() {
		Array<FileSystemInfo::FileInfo> root;
		#ifdef PLATFORM_WIN32
			root = StdFileSystemInfo().Find(Null);
			for (int i = 0; i < root.GetCount(); i++) {
				String n = root[i].filename;
				if (n != "A:\\" && n != "B:\\" && root[i].root_style == FileSystemInfo::ROOT_REMOVABLE) {
					return n;
				}
			}
		#endif

		#ifdef PLATFORM_POSIX
			root = StdFileSystemInfo().Find("/media/*");
			for (int i = 0; i < root.GetCount(); i++) {
				String fn = root[i].filename;
				if (*fn != '.' && fn.Find("floppy") < 0)
					return "/media/" + fn;
			}
		#endif

		return "";
	}
};

#endif
