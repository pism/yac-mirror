package de.mpg.mpimet.yacgui.ui.dialog.collector;


import java.util.ArrayList;
import java.util.Iterator;
import java.util.List;

public class Collector {
	
	private List<CollectEventListener> listeners = new ArrayList<CollectEventListener>();
	
	public synchronized void addCollectEventListener(CollectEventListener listener) {
		listeners.add(listener);
	}
	
	public synchronized void removeCollectEventListener(CollectEventListener listener) {
		listeners.remove(listener);
	}
	
	public void collectAll() {
		fireEvent();
	}
	
	private synchronized void fireEvent() {
		CollectEvent event = new CollectEvent(this);
		Iterator<CollectEventListener> i = listeners.iterator();
		while (i.hasNext()) {
			i.next().handleCollectEvent(event);
		}
	}
}
