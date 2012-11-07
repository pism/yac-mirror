package xml;

import java.util.List;

public class Coupling {
	
	private List<Component> components;
	private List<Transient> transients;
	private List<Grid> grids;
	private List<Couple> couples;
	
	public class Transient {
		private int id;
		private String transientStandardName;
		
		public int getId() {
			return id;
		}
		
		public String getTransientStandardName() {
			return transientStandardName;
		}
		
		public void setId(int id) {
			this.id = id;
		}
		
		public void setTransientStandardName(String transientStandardName) {
			this.transientStandardName = transientStandardName;
		}
	}

	public class Grid {
		private int id;
		private String aliasName;
		
		public int getId() {
			return id;
		}
		
		public String getAliasName() {
			return aliasName;
		}
		
		public void setId(int id) {
			this.id = id;
		}
		
		public void setAliasName(String aliasName) {
			this.aliasName = aliasName;
		}
	}
	
	public class Couple {
		private Component component1;
		private Component component2;
		private List<TransientCouple> transientCouples;
		
		public Component getComponent1() {
			return component1;
		}
		
		public Component getComponent2() {
			return component2;
		}
		
		public List<TransientCouple> getTransientCouples() {
			return transientCouples;
		}
		
		public void setComponent1(Component component1) {
			this.component1 = component1;
		}
		
		public void setComponent2(Component component2) {
			this.component2 = component2;
		}
		
		public void setTransientCouples(List<TransientCouple> transientCouples) {
			this.transientCouples = transientCouples;
		}
	}
	
	public class TransientCouple {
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
		
		public Component getSource() {
			return source;
		}
		
		public Component getTarget() {
			return target;
		}
		
		public int getCouplingPeriod() {
			return couplingPeriod;
		}
		
		public String getCouplingPeriodUnit() {
			return couplingPeriodUnit;
		}
		
		public String getCouplingOperation() {
			return couplingOperation;
		}
		
		public int getLag() {
			return lag;
		}
		
		public String getLagUnit() {
			return lagUnit;
		}
		
		public int getInterpolationDoneBy() {
			return interpolationDoneBy;
		}
		
		public List<String> getInterpolationMethod() {
			return interpolationMethod;
		}
		
		public double getMaskValue() {
			return maskValue;
		}
		
		public int getDebugOutputDoneBy() {
			return debugOutputDoneBy;
		}
		
		public boolean isDebugOutputBeforeInterpolation() {
			return debugOutputBeforeInterpolation;
		}
		
		public boolean isEnforceWriteRestart() {
			return enforceWriteRestart;
		}
		
		public void setSource(Component source) {
			this.source = source;
		}
		
		public void setTarget(Component target) {
			this.target = target;
		}
		
		public void setCouplingPeriod(int couplingPeriod) {
			this.couplingPeriod = couplingPeriod;
		}
		
		public void setCouplingPeriodUnit(String couplingPeriodUnit) {
			this.couplingPeriodUnit = couplingPeriodUnit;
		}
		
		public void setCouplingOperation(String couplingOperation) {
			this.couplingOperation = couplingOperation;
		}
		
		public void setLag(int lag) {
			this.lag = lag;
		}
		
		public void setLagUnit(String lagUnit) {
			this.lagUnit = lagUnit;
		}
		
		public void setInterpolationDoneBy(int interpolationDoneBy) {
			this.interpolationDoneBy = interpolationDoneBy;
		}
		
		public void setInterpolationMethod(List<String> interpolationMethod) {
			this.interpolationMethod = interpolationMethod;
		}
		
		public void setMaskValue(double maskValue) {
			this.maskValue = maskValue;
		}
		
		public void setDebugOutputDoneBy(int debugOutputDoneBy) {
			this.debugOutputDoneBy = debugOutputDoneBy;
		}
		
		public void setDebugOutputBeforeInterpolation(
				boolean debugOutputBeforeInterpolation) {
			this.debugOutputBeforeInterpolation = 
					debugOutputBeforeInterpolation;
		}
		
		public void setEnforceWriteRestart(boolean enforceWriteRestart) {
			this.enforceWriteRestart = enforceWriteRestart;
		}
	}

	public List<Component> getComponents() {
		return components;
	}

	public List<Transient> getTransients() {
		return transients;
	}

	public List<Grid> getGrids() {
		return grids;
	}

	public List<Couple> getCouples() {
		return couples;
	}

	public void setComponents(List<Component> components) {
		this.components = components;
	}

	public void setTransients(List<Transient> transients) {
		this.transients = transients;
	}

	public void setGrids(List<Grid> grids) {
		this.grids = grids;
	}

	public void setCouples(List<Couple> couples) {
		this.couples = couples;
	}
}
