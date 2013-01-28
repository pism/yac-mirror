package xml;

import java.util.List;

public class TransientCouple {
	
	/** ID referencing transient on both sides */
	private int transientId;
	/** source component: {1,2} */
	private int source;
	/** target component: {1,2} */
	private int target;
	private Timestep timestep;
	/** first or second component: {1,2} */
	private int interpolationDoneBy;
	private List<Interpolation> interpolations;
	private Double maskValue;
	/** "source" or "target" */
	private String debugOutputDoneBy;
	private boolean debugOutputBeforeInterpolation;
	private boolean enforceWriteRestart;
	
	public TransientCouple(int transientId, int source, int target,
			Timestep timestep,
			int interpolationDoneBy, List<Interpolation> interpolations,
			Double maskValue, String debugOutputDoneBy,
			boolean debugOutputBeforeInterpolation, 
			boolean enforceWriteRestart) {
		this.transientId = transientId;
		this.source = source;
		this.target = target;
		this.timestep = timestep;
		this.interpolationDoneBy = interpolationDoneBy;
		this.interpolations = interpolations;
		this.maskValue = maskValue;
		this.debugOutputDoneBy = debugOutputDoneBy;
		this.debugOutputBeforeInterpolation = debugOutputBeforeInterpolation;
		this.enforceWriteRestart = enforceWriteRestart;
	}

	public int getTransientId() {
		return transientId;
	}

	public int getSource() {
		return source;
	}

	public int getTarget() {
		return target;
	}
	
	public Timestep getTimestep() {
		return timestep;
	}

	public int getInterpolationDoneBy() {
		return interpolationDoneBy;
	}

	public List<Interpolation> getInterpolations() {
		return interpolations;
	}

	public Double getMaskValue() {
		return maskValue;
	}

	public String getDebugOutputDoneBy() {
		return debugOutputDoneBy;
	}

	public boolean isDebugOutputBeforeInterpolation() {
		return debugOutputBeforeInterpolation;
	}

	public boolean isEnforceWriteRestart() {
		return enforceWriteRestart;
	}
	
}
