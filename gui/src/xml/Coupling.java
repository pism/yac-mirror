package xml;

import java.util.List;
import java.util.Map;

public class Coupling {
	
	private List<Component> components;
	private Map<Integer, String> transients;
	private Map<Integer, String> grids;
	private List<Couple> couples;
	
	public class Couple {
		private int component1;
		private int component2;
		private List<TransientCouple> transientCouples;
		
		public Couple(int component1, int component2,
				List<TransientCouple> transientCouples) {
			this.component1 = component1;
			this.component2 = component2;
			this.transientCouples = transientCouples;
		}
		
		public int getComponent1() {
			return component1;
		}
		
		public int getComponent2() {
			return component2;
		}
		
		public List<TransientCouple> getTransientCouples() {
			return transientCouples;
		}
		
		public void setComponent1(int component1) {
			this.component1 = component1;
		}
		
		public void setComponent2(int component2) {
			this.component2 = component2;
		}
		
		public void setTransientCouples(List<TransientCouple> transientCouples) {
			this.transientCouples = transientCouples;
		}
	}
	
	public class TransientCouple {
		private int transientID;
		private int source;
		private int target;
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
		
		public TransientCouple(int transientID, int source, int target, 
				int couplingPeriod, String couplingPeriodUnit, 
				String couplingOperation, int lag, String lagUnit, 
				int interpolationDoneBy, List<String> interpolationMethod, 
				double maskValue, int debugOutputDoneBy, 
				boolean debugOutputBeforeInterpolation, 
				boolean enforceWriteRestart) {
			this.transientID = transientID;
			this.source = source;
			this.target = target;
			this.couplingPeriod = couplingPeriod;
			this.couplingPeriodUnit = couplingPeriodUnit;
			this.couplingOperation = couplingOperation;
			this.lag = lag;
			this.lagUnit = lagUnit;
			this.interpolationDoneBy = interpolationDoneBy;
			this.interpolationMethod = interpolationMethod;
			this.maskValue = maskValue;
			this.debugOutputDoneBy = debugOutputDoneBy;
			this.debugOutputBeforeInterpolation = 
					debugOutputBeforeInterpolation;
			this.enforceWriteRestart = enforceWriteRestart;
		}
		
		public int getTransientID() {
			return transientID;
		}
		
		public int getSource() {
			return source;
		}
		
		public int getTarget() {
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
		
		public void setTransientID(int transientID) {
			this.transientID = transientID;
		}
		
		public void setSource(int source) {
			this.source = source;
		}
		
		public void setTarget(int target) {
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

	public Map<Integer, String> getTransients() {
		return transients;
	}

	public Map<Integer, String> getGrids() {
		return grids;
	}

	public void setTransients(Map<Integer, String> transients) {
		this.transients = transients;
	}

	public void setGrids(Map<Integer, String> grids) {
		this.grids = grids;
	}

	public List<Couple> getCouples() {
		return couples;
	}

	public void setComponents(List<Component> components) {
		this.components = components;
	}

	public void setCouples(List<Couple> couples) {
		this.couples = couples;
	}
}
