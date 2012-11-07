package xml;

import java.util.List;

public class Coupling {
	
	private List<Component> components;
	private List<Transient> transients;
	private List<Grid> grids;
	private List<Couple> couples;
	
	private class Transient {
		private int id;
		private String transientStandardName;
	}

	private class Grid {
		private int id;
		private String aliasName;
	}
	
	private class Couple {
		private Component component1;
		private Component component2;
		private List<TransientCouple> transientCouples;
	}
	
	private class TransientCouple {
		private Component source;
		private Component target;
		private int couplingPeriod;
		private String couplingPeriodUnit;
		private String couplingOperation;
		private int lag;
		private String lagUnit;
		private int interpolationDoneBy;
		private List<String> interpolationMethod;	// TODO enum
		private double maskValue;
		private int debugOutputDoneBy;
		private boolean debugOutputBeforeInterpolation;
		private boolean enforceWriteRestart;
	}
}
