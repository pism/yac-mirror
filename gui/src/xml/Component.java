package xml;

import java.util.Map;

public class Component {

	private String id;
	private String name;
	private String model;
	private String simulated;
	private Map<Integer, String> transients;
	private Map<Integer, Integer> transientRefs;	// TODO needed?
	private Map<Integer, String> grids;
	
	public Component(String id, String name, String model, String simulated, 
			Map<Integer, String> transients, Map<Integer, String> grids) {
		this.id = id;
		this.name = name;
		this.model = model;
		this.simulated = simulated;
		this.transients = transients;
		this.grids = grids;
	}

	public String getId() {
		return id;
	}

	public void setId(String id) {
		this.id = id;
	}

	public String getName() {
		return name;
	}

	public void setName(String name) {
		this.name = name;
	}

	public String getModel() {
		return model;
	}

	public void setModel(String model) {
		this.model = model;
	}

	public String getSimulated() {
		return simulated;
	}

	public void setSimulated(String simulated) {
		this.simulated = simulated;
	}

	public Map<Integer, String> getTransients() {
		return transients;
	}
	
	public Map<Integer, Integer> getTransientRefs() {
		return transientRefs;
	}

	public void setTransients(Map<Integer, String> transients) {
		this.transients = transients;
	}
	
	public void setTransientRefs(Map<Integer, Integer> transientRefs) {
		this.transientRefs = transientRefs;
	}

	public Map<Integer, String> getGrids() {
		return grids;
	}

	public void setGrids(Map<Integer, String> grids) {
		this.grids = grids;
	}
}
