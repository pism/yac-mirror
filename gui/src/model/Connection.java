package model;

import java.util.ArrayList;
import java.util.List;

import util.Align;

public class Connection {

	private Align sourceAlign;
	private int sourceIndex;
	private List<Integer> targetIndex;
	
	public Connection(Align sourceAlign, int sourceIndex, int...targetIndex) {
		this.sourceAlign = sourceAlign;
		this.sourceIndex = sourceIndex;
		this.targetIndex = new ArrayList<Integer>();
		for (int index : targetIndex) {
			this.targetIndex.add(index);
		}
	}

	public boolean containsAsSource(int index) {
		return (sourceIndex == index);
	}

	public boolean containsAsTarget(int index) {
		return targetIndex.contains(Integer.valueOf(index));
	}

	@Deprecated
	public boolean contains(int index) {
		return (sourceIndex == index || targetIndex.contains(Integer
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
	
	public List<Integer> getConnectedIndex(Align align) {
		if (align == sourceAlign) {
			return targetIndex;
		}
		List<Integer> sourceIndex = new ArrayList<Integer>();
		sourceIndex.add(this.sourceIndex);
		return sourceIndex;
	}
}
