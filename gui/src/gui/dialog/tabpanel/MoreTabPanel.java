package gui.dialog.tabpanel;

import java.awt.BorderLayout;
import java.awt.Component;
import java.awt.FlowLayout;
import java.awt.event.ActionEvent;
import java.awt.event.ActionListener;

import javax.swing.BoxLayout;
import javax.swing.ButtonGroup;
import javax.swing.JCheckBox;
import javax.swing.JFormattedTextField;
import javax.swing.JLabel;
import javax.swing.JPanel;
import javax.swing.JRadioButton;
import javax.swing.JTextField;
import javax.swing.border.EmptyBorder;

import model.Connection;

import controller.GuiController;

import gui.dialog.collector.Collector;

public class MoreTabPanel extends TabPanel {

	private static final long serialVersionUID = -4615817689584953223L;

	private static final String TITLE_MORE = "More";

	private double maskValue = 999.0;
	private OutputDoneBy outputDoneBy;
	private boolean beforeInterpolation = false;
	private boolean enforceWriteRestart = false;

	private enum OutputDoneBy {

		SOURCE, TARGET;

		@Override
		public String toString() {
			switch (this) {
			case SOURCE:
				return "source";
			case TARGET:
				return "target";
			}
			return null;
		}
	}

	public MoreTabPanel(Collector collector, Connection connection,
			WindowSizeListener listener, String transientStandardName,
			String grid1, String grid2) {
		super(collector, connection, listener, transientStandardName, grid1,
				grid2);
		createLayout();
	}

	@Override
	protected void collect() {
//		GuiController.getInstance().setCouplingData(transientStandardName,
//				grid1, grid2, maskValue, outputDoneBy.toString(),
//				beforeInterpolation, enforceWriteRestart);
	}

	@Override
	protected void createLayout() {
		setLayout(new BorderLayout(5, 5));

		// top: headline
		JPanel top = createHeadlinePanel(TITLE_MORE);

		// center
		JPanel center = createCenterPanel();
		JPanel timestepOptionsPanel = createMoreOptionsPanel();
		center.add(timestepOptionsPanel);

		// bottom
		JPanel bottom = createBottomPanel();

		add(top, BorderLayout.PAGE_START);
		add(center, BorderLayout.CENTER);
		add(bottom, BorderLayout.PAGE_END);
	}

	private JPanel createMoreOptionsPanel() {
		JPanel moreOptionsPanel = new JPanel();
		moreOptionsPanel.setLayout(new BoxLayout(moreOptionsPanel,
				BoxLayout.PAGE_AXIS));

		// mask value
		JPanel maskPanel = new JPanel();
		JLabel maskLabel = new JLabel("Mask value: ");
		maskPanel.add(maskLabel);
		final JFormattedTextField maskValueTextField = new JFormattedTextField();
		maskValueTextField.setColumns(10);
		maskValueTextField.setValue(new Double(maskValue));
		maskValueTextField.setHorizontalAlignment(JTextField.RIGHT);
		maskValueTextField.addActionListener(new ActionListener() {
			@Override
			public void actionPerformed(ActionEvent arg0) {
				maskValue = (Double) maskValueTextField.getValue();
			}
		});
		maskPanel.add(maskValueTextField);

		// output done by
		JPanel debugModePanel = new JPanel();
		debugModePanel.setLayout(new BoxLayout(debugModePanel,
				BoxLayout.PAGE_AXIS));
		JLabel debugModeLabel = new JLabel("Debug mode: ");
		debugModeLabel.setAlignmentX(Component.CENTER_ALIGNMENT);
		debugModeLabel.setBorder(new EmptyBorder(5, 5, 5, 5));
		debugModePanel.add(debugModeLabel);
		JLabel doneByLabel = new JLabel("Output done by ");
		doneByLabel.setAlignmentX(Component.CENTER_ALIGNMENT);
		debugModePanel.add(doneByLabel);
		// radio buttons
		JPanel radioButtons = new JPanel();
		radioButtons.setLayout(new FlowLayout());
		final JRadioButton sourceButton = new JRadioButton(
				OutputDoneBy.SOURCE.toString());
		sourceButton.addActionListener(new ActionListener() {
			@Override
			public void actionPerformed(ActionEvent e) {
				outputDoneBy = sourceButton.isSelected() ? OutputDoneBy.SOURCE
						: OutputDoneBy.TARGET;
			}
		});
		final JRadioButton targetButton = new JRadioButton(
				OutputDoneBy.TARGET.toString());
		targetButton.addActionListener(new ActionListener() {
			@Override
			public void actionPerformed(ActionEvent e) {
				outputDoneBy = targetButton.isSelected() ? OutputDoneBy.TARGET
						: OutputDoneBy.SOURCE;
			}
		});
		ButtonGroup group = new ButtonGroup();
		group.add(sourceButton);
		group.add(targetButton);
		radioButtons.add(sourceButton);
		radioButtons.add(targetButton);
		debugModePanel.add(radioButtons);

		// before interpolation checkbox
		JPanel beforeInterpolationPanel = new JPanel();
		final JCheckBox beforeInterpolationCheckBox = new JCheckBox(
				" before interpolation");
		beforeInterpolationCheckBox.addActionListener(new ActionListener() {
			@Override
			public void actionPerformed(ActionEvent e) {
				beforeInterpolation = beforeInterpolationCheckBox.isSelected();
			}
		});
		beforeInterpolationPanel.add(beforeInterpolationCheckBox);

		// enforce write-restart
		JPanel enforceWriteRestartPanel = new JPanel();
		final JCheckBox enforceWriteRestartCheckBox = new JCheckBox(
				" enforce write-restart");
		enforceWriteRestartCheckBox.addActionListener(new ActionListener() {
			@Override
			public void actionPerformed(ActionEvent e) {
				enforceWriteRestart = enforceWriteRestartCheckBox.isSelected();
			}
		});
		enforceWriteRestartPanel.add(enforceWriteRestartCheckBox);

		moreOptionsPanel.add(maskPanel);
		moreOptionsPanel.add(debugModePanel);
		moreOptionsPanel.add(beforeInterpolationPanel);
		moreOptionsPanel.add(enforceWriteRestartPanel);
		return moreOptionsPanel;
	}

}
