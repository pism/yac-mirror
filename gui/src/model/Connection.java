package model;

import java.util.ArrayList;
import java.util.List;

import util.Align;

public class Connection {

	private Align sourceAlign;
	private int sourceIndex;
	private List<Integer> targetIndices;
	
	public Connection(Align sourceAlign, int sourceIndex, int...targetIndex) {
		this.sourceAlign = sourceAlign;
		this.sourceIndex = sourceIndex;
		this.targetIndices = new ArrayList<Integer>();
		for (int index : targetIndex) {
			this.targetIndices.add(index);
		}
	}

	public Connection(Align sourceAlign, int sourceIndex,
			List<Integer> targetIndices) {
		this.sourceAlign = sourceAlign;
		this.sourceIndex = sourceIndex;
		this.targetIndices = targetIndices;
	}

	public boolean containsAsSource(int index) {
		return (sourceIndex == index);
	}

	public boolean containsAsTarget(int index) {
		return targetIndices.contains(Integer.valueOf(index));
	}

	@Deprecated
	public boolean contains(int index) {
		return (sourceIndex == index || targetIndices.contains(Integer
				.valueOf(index)));
	}
	
	public Align getSourceAlign() {
		return sourceAlign;
	}
	
	public Align getTargetAlign() {
		return sourceAlign.getOther();
	}
	
	public int getSourceIndex() {
		return sourceIndex;
	}
	
	public List<Integer> getTargetIndices() {
		return targetIndices;
	}
	
	public List<Integer> getConnectedIndex(Align align) {
		if (align == sourceAlign) {
			return targetIndices;
		}
		List<Integer> sourceIndex = new ArrayList<Integer>();
		sourceIndex.add(this.sourceIndex);
		return sourceIndex;
	}
}
