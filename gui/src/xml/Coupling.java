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
