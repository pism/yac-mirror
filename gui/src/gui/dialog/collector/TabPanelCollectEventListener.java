package gui.dialog.collector;

import gui.dialog.tabpanel.TabPanel;

import java.util.EventObject;

public class TabPanelCollectEventListener implements CollectEventListener {
	
	private TabPanel tabPanel;
	
	public TabPanelCollectEventListener(TabPanel tabPanel) {
		this.tabPanel = tabPanel;
	}

	@Override
	public void handleCollectEvent(EventObject e) {
		tabPanel.onCollect();
	}

}
