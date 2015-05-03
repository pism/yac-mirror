package de.mpg.mpimet.yacgui.xml;

import java.util.ArrayList;
import java.util.List;

import de.mpg.mpimet.yacgui.xml.interpolation.Interpolation;


/**
 * Java representation of {@code <transient_couple>} xml element.
 * 
 * @author Maxim Yastremsky, Teresa Holfeld
 *
 */
public class TransientCouple {
	
	/** ID referencing same Transient on both sides */
	private int transientId;
	
	/** sourceComponentRef component: {1,2} */
	private int sourceComponentRef;
	
	/** targetComponentRef component: {1,2} */
	private int targetComponentRef;
	
	/** ID referencing TransientGridRef on sourceComponentRef side */
	private int sourceTransientGridRefId;
	
	/** ID referencing TransientGridRef on targetComponentRef side */
	private int targetTransientGridRefId;
	
	/** time step */
	private Timestep timestep;
	
	/** use source mask: {true, false} */
	private boolean useSourceMask;
	
	/** use target mask: {true, false} */
	private boolean useTargetMask;
	
	/** Interpolation sequence */
	private List<Interpolation> interpolations;
	
	/** mask value (optional, can be null) */
	private Double maskValue;
	
	/** debug mode */
	private DebugMode debugMode;
	
	/** enforce write restart */
	private boolean enforceWriteRestart;
	
	/**
	 * Creates a new TransientCouple object with all member variables.
	 * 
	 * @param transientId
	 * @param sourceComponentRef
	 * @param sourceTransientGridRefId
	 * @param targetTransienGridtRefId
	 * @param timestep
	 * @param useSourceMask
	 * @param useTargetMask
	 * @param interpolations
	 * @param maskValue
	 * @param debugMode
	 * @param enforceWriteRestart
	 */
	public TransientCouple(int transientId, int sourceComponentRef, int sourceTransientGridRefId, 
			int targetTransienGridtRefId, Timestep timestep, boolean useSourceMask,
			boolean useTargetMask, List<Interpolation> interpolations, Double maskValue,
			DebugMode debugMode, boolean enforceWriteRestart) {
		
		this.transientId = transientId; //TODO check here for multiple component task
		if (sourceComponentRef == 1) {
			this.sourceComponentRef = 1;
			this.targetComponentRef = 2;
		} else if (sourceComponentRef == 2) {
			this.sourceComponentRef = 2;
			this.targetComponentRef = 1;
		} else {
			throw new IllegalArgumentException("sourceComponentRef must be 1 or 2");
		}
		this.sourceTransientGridRefId = sourceTransientGridRefId;
		this.targetTransientGridRefId = targetTransienGridtRefId;
		this.timestep = timestep;
		this.useSourceMask = useSourceMask;
		this.useTargetMask = useTargetMask;
		this.interpolations = interpolations;
		this.maskValue = maskValue;
		this.debugMode = debugMode;
		this.enforceWriteRestart = enforceWriteRestart;
	}

	/**
	 * Copy constructor
	 * 
	 * @param transientCouple
	 */
	public TransientCouple(TransientCouple transientCouple) {
		this.transientId = transientCouple.transientId; //TODO check here for multiple component task
		this.sourceComponentRef = transientCouple.sourceComponentRef;
		this.targetComponentRef = transientCouple.targetComponentRef;
		this.sourceTransientGridRefId = transientCouple.sourceTransientGridRefId;
		this.targetTransientGridRefId = transientCouple.targetTransientGridRefId;
		
		Timestep step = transientCouple.timestep;
		this.timestep = new Timestep(step.getSource(), step.getTarget(), step.getCouplingPeriod(), 
				new String(step.getCouplingOperation().toString()), step.getSourceTimeLag(), step.getTargetTimeLag());

		this.useSourceMask = transientCouple.getUseSourceMask();
		this.useTargetMask = transientCouple.getUseTargetMask();
		this.interpolations = new ArrayList<Interpolation>(transientCouple.getInterpolations());
		
		if (transientCouple.maskValue != null) {
			this.maskValue = new Double(transientCouple.maskValue.doubleValue());
		}
		this.debugMode = new DebugMode(transientCouple.getDebugMode().isAtSourceBeforeInterpolation(),
				transientCouple.getDebugMode().isAtSourceAfterInterpolation(), 
				transientCouple.getDebugMode().isAtTarget());
		this.enforceWriteRestart = transientCouple.enforceWriteRestart;
	}

	public int getTransientId() {
		return transientId;
	}

	public int getSourceComponentRef() {
		return sourceComponentRef;
	}

	public int getTargetComponentRef() {
		return targetComponentRef;
	}
	
	public int getSourceTransientGridRefId() {
		return sourceTransientGridRefId;
	}
	
	public int getTargetTransientGridRefIf() {
		return targetTransientGridRefId;
	}
	
	public Timestep getTimestep() {
		return timestep;
	}
	
	public void setTimestep(Timestep timestep) {
		this.timestep = timestep;
	}

	public boolean getUseSourceMask() {
		return useSourceMask;
	}
	
	public boolean getUseTargetMask() {
		return useTargetMask;
	}
	
	public void setUseSourceMask(boolean useSourceMask) {
		this.useSourceMask = useSourceMask;
	}
	
	public void setUseTargetMask(boolean useTargetMask) {
		this.useTargetMask = useTargetMask;
	}

	public List<Interpolation> getInterpolations() {
		return interpolations;
	}
	
	public void setInterpolations(List<Interpolation> interpolations) {
		this.interpolations = interpolations;
	}

	public Double getMaskValue() {
		return maskValue;
	}
	
	public void setMaskValue(Double maskValue) {
		this.maskValue = maskValue;
	}

	public DebugMode getDebugMode() {
		return debugMode;
	}

	public void setDebugMode(DebugMode debugMode) {
		this.debugMode = debugMode;
	}
	
	public boolean isEnforceWriteRestart() {
		return enforceWriteRestart;
	}
	
	public void setEnforceWriteRestart(boolean enforceWriteRestart) {
		this.enforceWriteRestart = enforceWriteRestart;
	}

	/* (non-Javadoc)
	 * @see java.lang.Object#hashCode()			//TODO: check hash code and equals method for new parameter useSourceMask
	 */
	@Override
	public int hashCode() {
		final int prime = 31;
		int result = 1;
		result = prime * result + ((debugMode == null) ? 0 : debugMode.hashCode());
		result = prime * result + (enforceWriteRestart ? 1231 : 1237);
		result = prime * result + ((interpolations == null) ? 0 : interpolations.hashCode());
		result = prime * result + ((maskValue == null) ? 0 : maskValue.hashCode());
		result = prime * result + sourceComponentRef;
		result = prime * result + sourceTransientGridRefId;
		result = prime * result + targetComponentRef;
		result = prime * result + targetTransientGridRefId;
		result = prime * result + ((timestep == null) ? 0 : timestep.hashCode());
		result = prime * result + transientId;
		return result;
	}

	/* (non-Javadoc)
	 * @see java.lang.Object#equals(java.lang.Object)
	 */
	@Override
	public boolean equals(Object obj) {
		if (this == obj) {
			return true;
		}
		if (obj == null) {
			return false;
		}
		if (!(obj instanceof TransientCouple)) {
			return false;
		}
		TransientCouple other = (TransientCouple) obj;
		if (debugMode == null) {
			if (other.debugMode != null) {
				return false;
			}
		} else if (!debugMode.equals(other.debugMode)) {
			return false;
		}
		if (enforceWriteRestart != other.enforceWriteRestart) {
			return false;
		}
		if (interpolations == null) {
			if (other.interpolations != null) {
				return false;
			}
		} else if (!interpolations.equals(other.interpolations)) {
			return false;
		}
		if (maskValue == null) {
			if (other.maskValue != null) {
				return false;
			}
		} else if (!maskValue.equals(other.maskValue)) {
			return false;
		}
		if (sourceComponentRef != other.sourceComponentRef) {
			return false;
		}
		if (sourceTransientGridRefId != other.sourceTransientGridRefId) {
			return false;
		}
		if (targetComponentRef != other.targetComponentRef) {
			return false;
		}
		if (targetTransientGridRefId != other.targetTransientGridRefId) {
			return false;
		}
		if (timestep == null) {
			if (other.timestep != null) {
				return false;
			}
		} else if (!timestep.equals(other.timestep)) {
			return false;
		}
		if (transientId != other.transientId) {
			return false;
		}
		return true;
	}
	
}
