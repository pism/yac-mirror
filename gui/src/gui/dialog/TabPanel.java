package gui.dialog;

import java.util.ArrayList;
import java.util.Iterator;
import java.util.List;

import javax.swing.JPanel;

public abstract class TabPanel extends JPanel implements TabPanelInterface {

	private static final long serialVersionUID = 2049961763853894034L;
	
	private List<CollectEventListener> _listeners = 
			new ArrayList<CollectEventListener>();
	
	public synchronized void addEventListener(CollectEventListener listener) {
		_listeners.add(listener);
	}
	
	public synchronized void removeEventListener(
			CollectEventListener listener) {
		_listeners.remove(listener);
	}
	
	@Override
	public final void onCollect() {
		fireEvent();
		collect();
	}
	
	protected abstract void collect();
	
	private synchronized void fireEvent() {
		CollectEvent event = new CollectEvent(this);
		Iterator<CollectEventListener> i = _listeners.iterator();
		while (i.hasNext()) {
			i.next().handleCollectEvent(event);
		}
	}

}
